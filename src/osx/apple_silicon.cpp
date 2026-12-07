/* Copyright 2026 btop-olivia contributors
   Based on btop++, Copyright 2021 Aristocratos (jakob@qvantnet.com)

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

	   http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License.

indent = tab
tab-size = 4
*/

#include "apple_silicon.hpp"

#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <mach/mach.h>
#include <mach/mach_host.h>
#include <mach/vm_statistics.h>
#include <notify.h>
#include <sys/sysctl.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <mutex>

#include "../btop_log.hpp"
#include "smc.hpp"

namespace Apple {
	apple_info current;

	namespace {
		using clock = std::chrono::steady_clock;

		std::once_flag init_flag;
		std::unique_ptr<Cpu::SMCConnection> smc;
		std::vector<std::string> p_temp_keys, e_temp_keys, gpu_temp_keys;
		bool has_pstr = false, has_ppbr = false, has_pdtr = false;
		int thermal_token = -1;
		uint64_t page_size = 0;
		clock::time_point last_battery_read{};

		struct energy_reading {
			double watts = 0;
			bool live = false; //? true once the counter has produced a non-zero delta this session
			clock::time_point when{};
		};
		energy_reading cpu_energy, gpu_energy, ane_energy;

		template <typename T>
		struct CFReleaser {
			T ref;
			explicit CFReleaser(T r) : ref(r) {}
			~CFReleaser() { if (ref) CFRelease(ref); }
			CFReleaser(const CFReleaser&) = delete;
			CFReleaser& operator=(const CFReleaser&) = delete;
		};

		template <typename T>
		bool sysctl_value(const char* name, T& out) {
			T value{};
			size_t size = sizeof(value);
			if (sysctlbyname(name, &value, &size, nullptr, 0) != 0 or size != sizeof(value)) return false;
			out = value;
			return true;
		}

		optional<long long> cf_number(CFTypeRef ref) {
			if (ref == nullptr) return {};
			if (CFGetTypeID(ref) == CFNumberGetTypeID()) {
				long long v = 0;
				if (CFNumberGetValue((CFNumberRef)ref, kCFNumberLongLongType, &v)) return v;
			}
			else if (CFGetTypeID(ref) == CFDataGetTypeID()) {
				//? Device tree integers are stored as little endian data blobs
				const auto len = CFDataGetLength((CFDataRef)ref);
				if (len <= 0 or len > 8) return {};
				long long v = 0;
				const UInt8* bytes = CFDataGetBytePtr((CFDataRef)ref);
				for (CFIndex i = len - 1; i >= 0; --i) v = (v << 8) | bytes[i];
				return v;
			}
			return {};
		}

		//? Map logical cpu id -> 'P' / 'E' from the device tree. No guessing: unknown cores stay '?'
		void read_core_types() {
			io_registry_entry_t cpus = IORegistryEntryFromPath(kIOMainPortDefault, "IODeviceTree:/cpus");
			if (cpus == MACH_PORT_NULL) return;
			io_iterator_t iter = MACH_PORT_NULL;
			if (IORegistryEntryGetChildIterator(cpus, kIODeviceTreePlane, &iter) == KERN_SUCCESS) {
				io_registry_entry_t child;
				while ((child = IOIteratorNext(iter)) != MACH_PORT_NULL) {
					CFReleaser<CFTypeRef> type(IORegistryEntryCreateCFProperty(child, CFSTR("cluster-type"), kCFAllocatorDefault, 0));
					CFReleaser<CFTypeRef> id(IORegistryEntryCreateCFProperty(child, CFSTR("logical-cpu-id"), kCFAllocatorDefault, 0));
					auto cpu_id = cf_number(id.ref);
					char cluster = '?';
					if (type.ref != nullptr and CFGetTypeID(type.ref) == CFDataGetTypeID() and CFDataGetLength((CFDataRef)type.ref) >= 1)
						cluster = (char)CFDataGetBytePtr((CFDataRef)type.ref)[0];
					if (cpu_id.has_value() and *cpu_id >= 0 and *cpu_id < 1024 and (cluster == 'P' or cluster == 'E')) {
						if ((size_t)*cpu_id >= current.core_type.size()) current.core_type.resize(*cpu_id + 1, '?');
						current.core_type[*cpu_id] = cluster;
						if (cluster == 'P') current.p_count++;
						else current.e_count++;
					}
					IOObjectRelease(child);
				}
				IOObjectRelease(iter);
			}
			IOObjectRelease(cpus);
		}

		optional<double> average_temp(const std::vector<std::string>& keys) {
			if (not smc or keys.empty()) return {};
			double sum = 0;
			int count = 0;
			for (const auto& key : keys) {
				float v;
				if (smc->readFloat(key.c_str(), v) and plausible_die_temp(v)) {
					sum += v;
					count++;
				}
			}
			if (count == 0) return {};
			return sum / count;
		}

		optional<double> smc_float(bool available, const char* key) {
			if (not smc or not available) return {};
			float v;
			if (smc->readFloat(key, v) and v >= 0.0f and v < 1000.0f) return static_cast<double>(v);
			return {};
		}

		void init() {
			int arm64 = 0;
			current.apple_silicon = sysctl_value("hw.optional.arm64", arm64) and arm64 == 1;
			if (not current.apple_silicon) return;

			read_core_types();

			vm_size_t ps = 0;
			if (host_page_size(mach_host_self(), &ps) == KERN_SUCCESS) page_size = ps;

			try {
				smc = std::make_unique<Cpu::SMCConnection>();
				auto limit = [](std::vector<std::string> v) { if (v.size() > 24) v.resize(24); return v; };
				p_temp_keys = limit(smc->keysWithPrefix("Tp"));
				e_temp_keys = limit(smc->keysWithPrefix("Te"));
				gpu_temp_keys = limit(smc->keysWithPrefix("Tg"));
				float tmp;
				has_pstr = smc->readFloat("PSTR", tmp);
				has_ppbr = smc->readFloat("PPBR", tmp);
				has_pdtr = smc->readFloat("PDTR", tmp);
				Logger::info("Apple Silicon: SMC sensors Tp={} Te={} Tg={} PSTR={} PPBR={} PDTR={}",
					p_temp_keys.size(), e_temp_keys.size(), gpu_temp_keys.size(), has_pstr, has_ppbr, has_pdtr);
			}
			catch (const std::exception& e) {
				smc.reset();
				Logger::warning("Apple Silicon: SMC unavailable ({}), temperatures and power will show N/A", e.what());
			}

			if (notify_register_check("com.apple.system.thermalpressurelevel", &thermal_token) != NOTIFY_STATUS_OK)
				thermal_token = -1;

			Logger::info("Apple Silicon: {} performance cores, {} efficiency cores", current.p_count, current.e_count);
		}

		void read_memory() {
			auto& c = current;
			uint64_t memsize = 0;
			if (sysctl_value("hw.memsize", memsize)) c.mem_total = memsize;

			vm_statistics64_data_t vm{};
			mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
			if (page_size > 0 and host_statistics64(mach_host_self(), HOST_VM_INFO64, (host_info64_t)&vm, &count) == KERN_SUCCESS) {
				const uint64_t internal = vm.internal_page_count > vm.purgeable_count ? vm.internal_page_count - vm.purgeable_count : 0;
				c.app_mem = internal * page_size;
				c.wired = static_cast<uint64_t>(vm.wire_count) * page_size;
				c.compressed = static_cast<uint64_t>(vm.compressor_page_count) * page_size;
				c.compressed_original = static_cast<uint64_t>(vm.total_uncompressed_pages_in_compressor) * page_size;
				c.file_cache = static_cast<uint64_t>(vm.external_page_count + vm.purgeable_count) * page_size;
				//? Same definition as Activity Monitor's "Memory Used"
				c.mem_used = *c.app_mem + *c.wired + *c.compressed;
			}
			else {
				c.app_mem.reset(); c.wired.reset(); c.compressed.reset(); c.compressed_original.reset(); c.file_cache.reset(); c.mem_used.reset();
			}

			struct xsw_usage swap{};
			if (sysctl_value("vm.swapusage", swap)) {
				c.swap_used = swap.xsu_used;
				c.swap_total = swap.xsu_total;
			}
			else { c.swap_used.reset(); c.swap_total.reset(); }

			int level = 0;
			if (sysctl_value("kern.memorystatus_level", level) and level >= 0 and level <= 100) c.mem_free_level = level;
			else c.mem_free_level.reset();
			int pressure = 0;
			if (sysctl_value("kern.memorystatus_vm_pressure_level", pressure) and pressure > 0) c.pressure_level = pressure;
			else c.pressure_level.reset();
		}

		void read_battery() {
			auto& c = current;
			const auto now = clock::now();
			//? The battery gauge only updates every few seconds; reading the registry every 10s keeps overhead negligible
			if (last_battery_read != clock::time_point{} and now - last_battery_read < std::chrono::seconds(10)) return;
			last_battery_read = now;

			io_service_t service = IOServiceGetMatchingService(kIOMainPortDefault, IOServiceMatching("AppleSmartBattery"));
			if (service == MACH_PORT_NULL) {
				c.has_battery = false;
				c.battery_health.reset(); c.battery_cycles.reset(); c.battery_percent.reset(); c.on_ac.reset();
				return;
			}
			CFMutableDictionaryRef props_raw = nullptr;
			if (IORegistryEntryCreateCFProperties(service, &props_raw, kCFAllocatorDefault, 0) != KERN_SUCCESS or props_raw == nullptr) {
				IOObjectRelease(service);
				return;
			}
			CFReleaser<CFMutableDictionaryRef> props(props_raw);
			//? Newer macOS versions move the capacity keys into a nested "BatteryData" dictionary
			CFDictionaryRef battery_data = nullptr;
			if (auto bd = CFDictionaryGetValue(props.ref, CFSTR("BatteryData")); bd != nullptr and CFGetTypeID(bd) == CFDictionaryGetTypeID())
				battery_data = (CFDictionaryRef)bd;
			auto num = [&](CFStringRef key) -> optional<long long> {
				if (auto v = cf_number(CFDictionaryGetValue(props.ref, key)); v.has_value()) return v;
				if (battery_data != nullptr) return cf_number(CFDictionaryGetValue(battery_data, key));
				return {};
			};
			c.has_battery = true;

			if (auto cycles = num(CFSTR("CycleCount")); cycles.has_value() and *cycles >= 0) c.battery_cycles = static_cast<int>(*cycles);
			else c.battery_cycles.reset();

			auto design = num(CFSTR("DesignCapacity"));
			auto raw_max = num(CFSTR("AppleRawMaxCapacity"));
			if (design.has_value() and raw_max.has_value() and *design > 0 and *raw_max > 0)
				c.battery_health = static_cast<int>(std::lround(std::min(100.0, 100.0 * static_cast<double>(*raw_max) / static_cast<double>(*design))));
			else c.battery_health.reset();

			auto cur_raw = num(CFSTR("AppleRawCurrentCapacity"));
			if (cur_raw.has_value() and raw_max.has_value() and *raw_max > 0)
				c.battery_percent = static_cast<int>(std::lround(std::clamp(100.0 * static_cast<double>(*cur_raw) / static_cast<double>(*raw_max), 0.0, 100.0)));
			else if (auto pct = num(CFSTR("CurrentCapacity")); pct.has_value()) c.battery_percent = static_cast<int>(*pct);
			else c.battery_percent.reset();

			if (auto ext = CFDictionaryGetValue(props.ref, CFSTR("ExternalConnected")); ext != nullptr and CFGetTypeID(ext) == CFBooleanGetTypeID())
				c.on_ac = CFBooleanGetValue((CFBooleanRef)ext);
			else c.on_ac.reset();

			IOObjectRelease(service);
		}

		optional<double> fresh(const energy_reading& r, bool require_live) {
			if (require_live and not r.live) return {};
			if (r.when == clock::time_point{} or clock::now() - r.when > std::chrono::seconds(10)) return {};
			return r.watts;
		}
	}

	void ioreport_energy(const std::string& channel, double watts) {
		if (not std::isfinite(watts) or watts < 0) return;
		energy_reading* target = nullptr;
		if (channel == "CPU Energy") target = &cpu_energy;
		else if (channel == "GPU Energy") target = &gpu_energy;
		else if (channel == "ANE") target = &ane_energy;
		if (target == nullptr) return;
		target->watts = watts;
		target->when = clock::now();
		if (watts > 0) target->live = true;
	}

	auto smc_gpu_temp() -> optional<double> {
		std::call_once(init_flag, init);
		//? Shared by the upstream GPU line and the Apple rows; read the sensors at most every 500 ms
		static clock::time_point last{};
		static optional<double> cached;
		const auto now = clock::now();
		if (last == clock::time_point{} or now - last > std::chrono::milliseconds(500)) {
			cached = average_temp(gpu_temp_keys);
			last = now;
		}
		return cached;
	}

	auto collect(const std::vector<long long>& core_usage) -> const apple_info& {
		std::call_once(init_flag, init);
		auto& c = current;
		if (not c.apple_silicon) return c;

		//? P / E cluster utilisation
		double p_sum = 0, e_sum = 0;
		int p_n = 0, e_n = 0;
		for (size_t i = 0; i < core_usage.size() and i < c.core_type.size(); i++) {
			if (c.core_type[i] == 'P') { p_sum += core_usage[i]; p_n++; }
			else if (c.core_type[i] == 'E') { e_sum += core_usage[i]; e_n++; }
		}
		c.p_usage = p_n > 0 ? optional<double>(p_sum / p_n) : std::nullopt;
		c.e_usage = e_n > 0 ? optional<double>(e_sum / e_n) : std::nullopt;

		//? Temperatures
		c.p_temp = average_temp(p_temp_keys);
		c.e_temp = average_temp(e_temp_keys);
		c.gpu_temp = smc_gpu_temp();

		//? Power
		c.sys_power = smc_float(has_pstr, "PSTR");
		c.battery_power = smc_float(has_ppbr, "PPBR");
		c.adapter_power = smc_float(has_pdtr, "PDTR");
		c.cpu_power = fresh(cpu_energy, true);
		c.gpu_power = fresh(gpu_energy, false);
		//? ANE is legitimately 0 W when idle, so trust it once either it or the CPU counter has proven live
		c.ane_power = (ane_energy.live or cpu_energy.live) ? fresh(ane_energy, false) : std::nullopt;

		//? Thermal pressure
		if (thermal_token >= 0) {
			uint64_t state = 0;
			if (notify_get_state(thermal_token, &state) == NOTIFY_STATUS_OK and state <= 4) c.thermal_level = static_cast<int>(state);
			else c.thermal_level.reset();
		}

		read_memory();
		read_battery();
		return c;
	}

	bool is_apple_silicon() {
		std::call_once(init_flag, init);
		return current.apple_silicon;
	}

	auto thermal_name(int level) -> std::string {
		switch (level) {
			case 0: return "nominal";
			case 1: return "moderate";
			case 2: return "heavy";
			case 3: return "trapping";
			case 4: return "sleeping";
			default: return "unknown";
		}
	}

	auto pressure_name(int level) -> std::string {
		switch (level) {
			case 1: return "normal";
			case 2: return "warning";
			case 4: return "critical";
			default: return "unknown";
		}
	}
}
