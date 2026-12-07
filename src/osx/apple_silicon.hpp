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

#pragma once

//* Apple Silicon extras for btop-olivia.
//* Every value is a std::optional: an empty optional means the measurement is not
//* available on this machine (or without root) and must be shown as N/A.
//* Nothing in here is estimated or synthesised.

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace Apple {

	//? A powered die never reads below room temperature; SMC sensors of a power-gated block
	//? (e.g. an idle GPU while the display sleeps) report ~0 °C placeholders, which are not readings.
	constexpr bool plausible_die_temp(double celsius) { return celsius >= 10.0 and celsius < 130.0; }
	using std::optional;

	struct apple_info {
		bool apple_silicon = false;

		//? Core topology, from IODeviceTree:/cpus "cluster-type" per logical cpu
		int p_count = 0, e_count = 0;
		std::vector<char> core_type; // 'P', 'E' or '?' indexed by logical cpu id

		//? Cluster utilisation (average of per-core usage), percent
		optional<double> p_usage, e_usage;

		//? Temperatures in Celsius, averaged over SMC die sensors (Tp* / Te* / Tg* keys)
		optional<double> p_temp, e_temp, gpu_temp;

		//? Power in Watts
		optional<double> sys_power;      // SMC PSTR: total system power
		optional<double> battery_power;  // SMC PPBR: battery rail power
		optional<double> adapter_power;  // SMC PDTR: power drawn from the charger
		optional<double> cpu_power;      // IOReport "Energy Model" CPU Energy (only if the counter is live)
		optional<double> gpu_power;      // IOReport "Energy Model" GPU Energy (collected by the upstream GPU code)
		optional<double> ane_power;      // IOReport "Energy Model" ANE (only if the counter is live)

		//? Thermal pressure from notify(3) key com.apple.system.thermalpressurelevel
		optional<int> thermal_level;     // 0 nominal, 1 moderate, 2 heavy, 3 trapping, 4 sleeping

		//? Unified memory, bytes
		optional<uint64_t> mem_total, mem_used, app_mem, wired, compressed, compressed_original, file_cache, swap_used, swap_total;
		optional<int> mem_free_level;    // kern.memorystatus_level: percent of memory considered free by the kernel
		optional<int> pressure_level;    // kern.memorystatus_vm_pressure_level: 1 normal, 2 warning, 4 critical

		//? Battery
		bool has_battery = false;
		optional<bool> on_ac;
		optional<int> battery_health;    // AppleRawMaxCapacity / DesignCapacity, percent
		optional<int> battery_cycles;
		optional<int> battery_percent;
	};

	//* Latest collected values, owned by the runner thread
	extern apple_info current;

	//* Collect all Apple Silicon extras. core_usage is the latest per-core usage in percent.
	auto collect(const std::vector<long long>& core_usage) -> const apple_info&;

	//* Called by the upstream IOReport GPU sampler for additional Energy Model channels
	void ioreport_energy(const std::string& channel, double watts);

	//* GPU temperature from SMC Tg* sensors, used when IOHID exposes no GPU sensor (M4 and newer)
	auto smc_gpu_temp() -> optional<double>;

	//* Thread safe one-time detection (also initialises the SMC sensor lists)
	bool is_apple_silicon();

	auto thermal_name(int level) -> std::string;
	auto pressure_name(int level) -> std::string;
}
