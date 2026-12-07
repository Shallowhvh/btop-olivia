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

#include "btop_olivia.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iostream>
#include <mutex>

#include <fmt/format.h>

#include "btop_config.hpp"
#include "btop_input.hpp"
#include "btop_log.hpp"
#include "btop_shared.hpp"
#include "btop_theme.hpp"
#include "btop_tools.hpp"

using std::string;
using std::vector;
using namespace Tools;
namespace fs = std::filesystem;

namespace Olivia {

	//* Themes ------------------------------------------------------------------------------------>
	namespace {
		const std::unordered_map<string, std::unordered_map<string, string>> builtin_themes = {
#include "btop_olivia_themes.inc"
		};
	}

	const vector<string> theme_names = { "guts", "sour", "guts-spilled", "vampire", "deja-vu", "favorite-crime" };

	auto builtin_theme(const string& name) -> const std::unordered_map<string, string>* {
		auto it = builtin_themes.find(name);
		return it == builtin_themes.end() ? nullptr : &it->second;
	}

	namespace {
		bool cli_minimal = false;
		std::optional<string> cli_csv;
	}

	void set_cli_overrides(bool minimal, std::optional<string> csv_path) {
		cli_minimal = minimal;
		cli_csv = std::move(csv_path);
	}

	bool decorations() {
		return not cli_minimal and not Config::getB("minimal_mode") and not Config::getB("tty_mode");
	}

	//* Artwork ----------------------------------------------------------------------------------->
	//? All artwork is original and drawn for this project.
	//? Block glyphs (█ ▀ ▄ ▓) take the gradient color, ✦ ✧ ⋆ take deco_fg and ♡ takes deco_alt.

	auto banner_lines() -> const vector<string>& {
		static const vector<string> lines = {
			"██                                       ✦",
			"██▄▄▄▄▄    ▄▄██▄▄   ▄▄▄▄▄▄▄   ▄▄▄▄▄▄▄       ⋆",
			"██▀▀▀▀██▄  ▀▀██▀▀ ▄██▀▀▀▀██▄ ██▀▀▀▀██▄   ♡",
			"██▄▄▄▄██▀    ██▄▄ ▀██▄▄▄▄██▀ ██▄▄▄▄██▀",
			"▀▀▀█▀▀▀▀      ▀▀█   ▀▀█▀▀▀   ██▀▀█▀▀    ✧",
			"   ▀            ▀     ▀      ▀▀  ▀",
		};
		static const vector<string> minimal = {
			"██",
			"██▄▄▄▄▄    ▄▄██▄▄   ▄▄▄▄▄▄▄   ▄▄▄▄▄▄▄",
			"██▀▀▀▀██▄  ▀▀██▀▀ ▄██▀▀▀▀██▄ ██▀▀▀▀██▄",
			"██▄▄▄▄██▀    ██▄▄ ▀██▄▄▄▄██▀ ██▄▄▄▄██▀",
			"▀▀▀▀▀▀▀▀      ▀▀▀   ▀▀▀▀▀▀   ██▀▀▀▀▀",
			"                             ▀▀",
		};
		return decorations() ? lines : minimal;
	}

	auto butterfly_lines() -> const vector<string>& {
		static const vector<string> lines = {
			"   ⋆  ╲   ╱  ⋆",
			" ▄▄▄▄  ╲ ╱  ▄▄▄▄",
			"█▓▓▓▓█▄ █ ▄█▓▓▓▓█",
			" ▀█▓▓▓▓███▓▓▓▓█▀",
			"  ▄█▓▓▓███▓▓▓█▄",
			"  ▀▀▀▀▀ ▀ ▀▀▀▀▀  ♡",
		};
		return lines;
	}

	string render_line(const string& line, size_t row, size_t width, const string& gradient, int reveal_cols) {
		if (width == 0) width = std::max<size_t>(1, ulen(line));
		const auto& grad = Theme::g(gradient);
		string out, last_color;
		size_t col = 0;
		for (size_t i = 0; i < line.size(); col++) {
			//? Decode one UTF-8 character
			const unsigned char c = line[i];
			const size_t len = (c < 0x80) ? 1 : ((c >> 5) == 0x6) ? 2 : ((c >> 4) == 0xE) ? 3 : 4;
			const string ch = line.substr(i, len);
			i += len;
			if (reveal_cols >= 0 and (int)col >= reveal_cols) break;
			if (ch == " ") { out += Mv::r(1); continue; }

			string color;
			if (ch == "✦" or ch == "✧" or ch == "⋆") color = Theme::c("deco_fg");
			else if (ch == "♡" or ch == "▓") color = Theme::c("deco_alt");
			else if (ch == "╲" or ch == "╱") color = Theme::c("inactive_fg");
			else {
				//? Horizontal gradient; the drips on the lower rows lean towards the gradient end
				const int idx = std::clamp((int)(col * 100 / width) + (row >= 4 ? (int)row * 6 : 0), 0, 100);
				color = grad.at(idx);
			}
			if (color != last_color) { out += color; last_color = color; }
			out += ch;
		}
		return out;
	}

	string render_art(const vector<string>& lines, int y, int x, const string& gradient, int reveal_cols) {
		size_t width = 0;
		for (const auto& l : lines) width = std::max(width, ulen(l));
		string out;
		for (size_t row = 0; row < lines.size(); row++)
			out += Mv::to(y + (int)row, x) + render_line(lines[row], row, width, gradient, reveal_cols);
		return out + Fx::reset;
	}

	string box_motif(int x, int y, int width, const string& line_color) {
		if (not decorations() or width < 30) return "";
		return Mv::to(y, x + width - 10) + line_color + "╴" + Theme::c("deco_fg") + "✦" + ' ' + Theme::c("deco_alt") + "♡"
			+ ' ' + Theme::c("deco_fg") + "✦" + line_color + "╶";
	}

	void intro(int max_ms) {
		using namespace std::chrono;
		if (not decorations() or Term::width < 50 or Term::height < 16) return;
		const auto& banner = banner_lines();
		const auto& fly = butterfly_lines();
		size_t bw = 0;
		for (const auto& l : banner) bw = std::max(bw, ulen(l));
		const int by = std::max(1, Term::height / 2 - 7);
		const int bx = std::max(1, Term::width / 2 - (int)bw / 2);
		const int fy = by + 8;
		const int fx = std::max(1, Term::width / 2 - 9);

		//? A few fixed "stars" scattered around the banner
		const vector<std::pair<int, int>> stars = {
			{by - 1, bx - 6}, {by + 2, bx + (int)bw + 5}, {by + 6, bx - 3}, {fy + 2, fx - 12},
			{fy, fx + 24}, {by - 1, bx + (int)bw - 2}, {fy + 5, fx + 26}, {by + 4, bx - 10}
		};
		const vector<string> star_frames = { "⋆", "✧", "✦", "✧" };

		const int frames = 13;
		const int frame_ms = std::max(20, max_ms / frames);
		const auto start = steady_clock::now();
		std::cout << Term::sync_start << Term::clear << Theme::c("main_bg") << Term::sync_end << std::flush;
		for (int f = 0; f <= frames; f++) {
			string out = Term::sync_start + Fx::reset;
			const int reveal = (int)((bw + 2) * f / frames);
			out += render_art(banner, by, bx, "banner", reveal);
			if (f > frames / 2) out += render_art(fly, fy, fx, "banner", (int)(18 * (f - frames / 2) / (frames / 2.0)));
			for (size_t s = 0; s < stars.size(); s++) {
				const auto& [sy, sx] = stars[s];
				if (sy < 1 or sx < 1 or sy > Term::height or sx > Term::width) continue;
				out += Mv::to(sy, sx) + Theme::c(s % 2 == 0 ? "deco_fg" : "deco_alt") + star_frames[(f + s) % star_frames.size()];
			}
			if (f == frames) {
				const string tag = "an unofficial fan edition of btop++";
				out += Mv::to(fy + 7, Term::width / 2 - (int)tag.size() / 2) + Theme::c("graph_text") + Fx::i + tag + Fx::ui;
			}
			out += Fx::reset + Term::sync_end;
			std::cout << out << std::flush;
			//? Any key skips the intro
			if (Input::poll(frame_ms)) { Input::get(); break; }
			if (duration_cast<milliseconds>(steady_clock::now() - start).count() > max_ms + 200) break;
		}
		std::cout << Term::clear << std::flush;
	}

	//* Session statistics ------------------------------------------------------------------------>
	const vector<MetricDef> metrics = {
		{"cpu_total",       "CPU total",          "%",   0},
		{"cpu_p",           "P-cores",            "%",   0},
		{"cpu_e",           "E-cores",            "%",   0},
		{"cpu_temp",        "CPU temp",           "°C",  0},
		{"cpu_p_temp",      "P-cluster temp",     "°C",  1},
		{"cpu_e_temp",      "E-cluster temp",     "°C",  1},
		{"gpu_usage",       "GPU",                "%",   0},
		{"gpu_temp",        "GPU temp",           "°C",  1},
		{"power_system",    "System power",       "W",   2},
		{"power_cpu",       "CPU power",          "W",   2},
		{"power_gpu",       "GPU power",          "W",   2},
		{"power_ane",       "ANE power",          "W",   2},
		{"power_battery",   "Battery power",      "W",   2},
		{"power_adapter",   "Adapter input",      "W",   2},
		{"mem_used",        "Memory used",        "GiB", 2},
		{"mem_app",         "App memory",         "GiB", 2},
		{"mem_wired",       "Wired",              "GiB", 2},
		{"mem_compressed",  "Compressed",         "GiB", 2},
		{"mem_free_level",  "Memory free level",  "%",   0},
		{"swap_used",       "Swap used",          "GiB", 2},
		{"battery",         "Battery",            "%",   0},
		{"thermal_level",   "Thermal pressure",   "lvl", 0},
		{"refresh_ms",      "Refresh interval",   "ms",  0},
	};

	namespace {
		std::mutex stats_mutex;
		std::unordered_map<string, Stat> stats;
		std::unordered_map<string, double> cycle_values;
		std::chrono::steady_clock::time_point session_start{};

		std::ofstream csv_file;
		fs::path csv_path;
		bool csv_failed = false;
		uint64_t csv_last_ms = 0;

		std::atomic<bool> power_on_battery{false};
		std::atomic<int> power_battery_percent{-1};
		std::atomic<int> power_thermal{-1};

		fs::path default_csv_path() {
			fs::path dir = Config::conf_dir.empty() ? fs::temp_directory_path() : Config::conf_dir / "logs";
			const string stamp = strf_time("%Y%m%d-%H%M%S");
			return dir / ("session-" + stamp + ".csv");
		}

		void csv_write(const std::unordered_map<string, double>& values) {
			if (not Config::getB("csv_logging") and not cli_csv.has_value()) {
				if (csv_file.is_open()) csv_file.close();
				csv_path.clear();
				csv_failed = false;
				return;
			}
			if (csv_failed) return;

			const uint64_t now = time_ms();
			const uint64_t interval = static_cast<uint64_t>(std::max(0, Config::getI("csv_interval"))) * 1000;
			if (interval > 0 and csv_last_ms > 0 and now - csv_last_ms < interval) return;
			csv_last_ms = now;

			if (not csv_file.is_open()) {
				if (cli_csv.has_value() and not cli_csv->empty()) csv_path = fs::path(*cli_csv);
				else csv_path = Config::getS("csv_log_file").empty() ? default_csv_path() : fs::path(Config::getS("csv_log_file"));
				std::error_code ec;
				if (csv_path.has_parent_path()) fs::create_directories(csv_path.parent_path(), ec);
				const bool exists = fs::exists(csv_path, ec) and fs::file_size(csv_path, ec) > 0;
				csv_file.open(csv_path, std::ios::app);
				if (not csv_file.good()) {
					Logger::error("CSV logging: could not open {}", csv_path.string());
					csv_failed = true;
					csv_path.clear();
					return;
				}
				Logger::info("CSV logging to {}", csv_path.string());
				if (not exists) {
					csv_file << "timestamp,unix_ms";
					for (const auto& m : metrics) csv_file << ',' << m.key;
					csv_file << '\n';
				}
			}

			string row = strf_time("%Y-%m-%dT%H:%M:%S") + ',' + std::to_string(now);
			for (const auto& m : metrics) {
				row += ',';
				//? Unavailable readings are written as empty fields, never as zeros
				if (auto it = values.find(m.key); it != values.end()) row += fmt::format("{:.{}f}", it->second, std::max(m.decimals, 2));
			}
			csv_file << row << '\n';
			csv_file.flush();
		}

		string format_value(double v, const MetricDef& m) {
			const string unit = m.unit;
			return fmt::format("{:.{}f}", v, m.decimals) + (unit == "lvl" ? "" : (unit == "%" or unit == "°C") ? unit : " " + unit);
		}
	}

	void Stat::add(double value) {
		last = value;
		if (count == 0) { min = max = value; }
		else { min = std::min(min, value); max = std::max(max, value); }
		sum += value;
		count++;
	}

	void record(const string& key, double value) {
		if (not std::isfinite(value)) return;
		std::lock_guard lock(stats_mutex);
		cycle_values[key] = value;
	}

	void end_cycle() {
		std::unordered_map<string, double> values;
		{
			std::lock_guard lock(stats_mutex);
			if (cycle_values.empty()) return;
			if (session_start == std::chrono::steady_clock::time_point{}) session_start = std::chrono::steady_clock::now();
			cycle_values["refresh_ms"] = static_cast<double>(effective_update_ms());
			for (const auto& [k, v] : cycle_values) stats[k].add(v);
			values.swap(cycle_values);
		}
		csv_write(values);
	}

	auto session_rows() -> vector<std::array<string, 5>> {
		std::lock_guard lock(stats_mutex);
		vector<std::array<string, 5>> rows;
		for (const auto& m : metrics) {
			auto it = stats.find(m.key);
			if (it == stats.end() or it->second.count == 0) continue;
			const auto& s = it->second;
			if (string(m.key) == "thermal_level") {
				static const std::array<string, 5> names = {"nominal", "moderate", "heavy", "trapping", "sleeping"};
				auto name = [&](double v) { int i = (int)std::lround(v); return (i >= 0 and i < 5) ? names[i] : string("?"); };
				rows.push_back({m.label, name(s.last), name(s.min), fmt::format("{:.2f}", s.avg()), name(s.max)});
				continue;
			}
			rows.push_back({m.label, format_value(s.last, m), format_value(s.min, m), format_value(s.avg(), m), format_value(s.max, m)});
		}
		return rows;
	}

	auto session_seconds() -> uint64_t {
		std::lock_guard lock(stats_mutex);
		if (session_start == std::chrono::steady_clock::time_point{}) return 0;
		return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - session_start).count();
	}

	void reset_session() {
		std::lock_guard lock(stats_mutex);
		stats.clear();
		session_start = {};
	}

	namespace Csv {
		auto path() -> fs::path { return csv_path; }
		void stop() {
			if (csv_file.is_open()) csv_file.close();
		}
	}

	//* Adaptive refresh -------------------------------------------------------------------------->
	void set_power_state(bool on_battery, int battery_percent, int thermal_level) {
		power_on_battery = on_battery;
		power_battery_percent = battery_percent;
		power_thermal = thermal_level;
	}

	auto effective_update_ms() -> uint64_t {
		const uint64_t base = static_cast<uint64_t>(std::max(100, Config::getI("update_ms")));
		if (not Config::getB("adaptive_refresh")) return base;
		uint64_t result = base;
		if (power_on_battery) {
			const uint64_t battery = static_cast<uint64_t>(std::max(100, Config::getI("battery_update_ms")));
			result = std::max(result, battery);
			//? Below 20% battery, slow down further to save energy
			if (power_battery_percent >= 0 and power_battery_percent <= 20) result = std::max(result, battery * 2);
		}
		//? Under heavy thermal pressure the monitor backs off too
		if (power_thermal >= 2) result = std::max(result, base * 2);
		return result;
	}

	auto refresh_reason() -> string {
		if (not Config::getB("adaptive_refresh") or effective_update_ms() == static_cast<uint64_t>(std::max(100, Config::getI("update_ms")))) return "";
		if (power_thermal >= 2) return "hot";
		if (power_on_battery and power_battery_percent >= 0 and power_battery_percent <= 20) return "low";
		return "bat";
	}
}
