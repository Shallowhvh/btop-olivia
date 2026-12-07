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

//* btop-olivia: an unofficial, fan-made Olivia Rodrigo inspired edition of btop++.
//* This module keeps all "Olivia Edition" additions in one place so the upstream
//* architecture stays recognisable: built-in themes, artwork, decorations, the
//* optional intro, session statistics, CSV logging and adaptive refresh.

#include <array>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace Olivia {
	using std::string;
	using std::vector;

	//* Built-in themes. Names are what "color_theme" accepts.
	extern const vector<string> theme_names;
	auto builtin_theme(const string& name) -> const std::unordered_map<string, string>*;

	//* Command line overrides that are not written to the config file
	void set_cli_overrides(bool minimal, std::optional<string> csv_path);

	//* True when decorative elements should be drawn (not minimal mode, not tty mode)
	bool decorations();

	//* Banner art (6 lines, the same height as the upstream banner)
	auto banner_lines() -> const vector<string>&;

	//* Small butterfly artwork
	auto butterfly_lines() -> const vector<string>&;

	//* Render one artwork line without cursor positioning (spaces become cursor moves)
	string render_line(const string& line, size_t row, size_t width, const string& gradient, int reveal_cols = -1);

	//* Render artwork lines at y/x using the current theme: block glyphs use gradient <gradient>,
	//* stars / hearts use the decoration colors
	string render_art(const vector<string>& lines, int y, int x, const string& gradient, int reveal_cols = -1);

	//* Decorative motif drawn on the bottom border of a box, empty in minimal mode
	string box_motif(int x, int y, int width, const string& line_color);

	//* Optional startup animation. Returns immediately when disabled. Skippable with any key.
	void intro(int max_ms = 650);

	//* Session statistics ---------------------------------------------------------------------->
	struct Stat {
		double last = 0, min = 0, max = 0, sum = 0;
		uint64_t count = 0;
		void add(double value);
		double avg() const { return count > 0 ? sum / static_cast<double>(count) : 0; }
	};

	struct MetricDef {
		const char* key;
		const char* label;
		const char* unit;
		int decimals;
	};

	//* Ordered list of every metric that can be recorded (also the CSV column order)
	extern const vector<MetricDef> metrics;

	//* Record a value for the current refresh cycle (thread safe)
	void record(const string& key, double value);

	//* Finish a refresh cycle: writes a CSV row when logging is enabled
	void end_cycle();

	//* Snapshot of the session statistics: {label, last, min, avg, max} formatted, only recorded metrics
	auto session_rows() -> vector<std::array<string, 5>>;

	//* Seconds since the first recorded cycle
	auto session_seconds() -> uint64_t;

	//* Reset all session statistics
	void reset_session();

	//* CSV performance logging --------------------------------------------------------------->
	namespace Csv {
		//* Path of the active log file, empty when not logging
		auto path() -> std::filesystem::path;
		//* Close the log file
		void stop();
	}

	//* Adaptive refresh ------------------------------------------------------------------------>
	//* Update the power state used for adaptive refresh (runner thread)
	void set_power_state(bool on_battery, int battery_percent, int thermal_level);

	//* The refresh interval actually used, based on update_ms and the power state
	auto effective_update_ms() -> uint64_t;

	//* Short reason shown next to the interval when it was adapted, empty otherwise
	auto refresh_reason() -> string;
}
