// SPDX-License-Identifier: Apache-2.0
// Tests for the btop-olivia additions (src/btop_olivia.cpp)

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "btop_config.hpp"
#include "btop_olivia.hpp"
#include "osx/apple_silicon.hpp"

TEST(olivia, stat_min_max_avg) {
	Olivia::Stat s;
	s.add(10);
	s.add(30);
	s.add(20);
	EXPECT_EQ(s.count, 3u);
	EXPECT_DOUBLE_EQ(s.min, 10);
	EXPECT_DOUBLE_EQ(s.max, 30);
	EXPECT_DOUBLE_EQ(s.avg(), 20);
	EXPECT_DOUBLE_EQ(s.last, 20);
}

TEST(olivia, stat_negative_first_value) {
	Olivia::Stat s;
	s.add(-5);
	s.add(-1);
	EXPECT_DOUBLE_EQ(s.min, -5);
	EXPECT_DOUBLE_EQ(s.max, -1);
}

TEST(olivia, builtin_themes_complete) {
	const std::vector<std::string> required = {
		"main_bg", "main_fg", "title", "hi_fg", "selected_bg", "selected_fg", "inactive_fg", "graph_text", "meter_bg",
		"proc_misc", "cpu_box", "mem_box", "net_box", "proc_box", "div_line", "deco_fg", "deco_alt",
		"proc_pause_bg", "proc_follow_bg", "proc_banner_bg", "proc_banner_fg", "followed_bg", "followed_fg",
	};
	const std::vector<std::string> gradients = { "temp", "cpu", "free", "cached", "available", "used", "download", "upload", "process", "banner" };
	ASSERT_EQ(Olivia::theme_names.size(), 6u);
	for (const auto& name : Olivia::theme_names) {
		const auto* theme = Olivia::builtin_theme(name);
		ASSERT_NE(theme, nullptr) << name;
		for (const auto& key : required) {
			ASSERT_TRUE(theme->contains(key)) << name << " is missing " << key;
			EXPECT_TRUE(theme->at(key).starts_with('#')) << name << ":" << key;
		}
		for (const auto& g : gradients)
			for (const auto* part : { "_start", "_mid", "_end" })
				EXPECT_TRUE(theme->contains(g + part)) << name << " is missing " << g << part;
	}
	EXPECT_EQ(Olivia::builtin_theme("not-a-theme"), nullptr);
}

TEST(olivia, guts_is_default_theme) {
	EXPECT_EQ(Config::getS("color_theme"), "guts");
}

TEST(olivia, adaptive_refresh) {
	Config::set("update_ms", 2000);
	Config::set("battery_update_ms", 3000);
	Config::set("adaptive_refresh", true);

	Olivia::set_power_state(false, 80, 0);
	EXPECT_EQ(Olivia::effective_update_ms(), 2000u);
	EXPECT_EQ(Olivia::refresh_reason(), "");

	Olivia::set_power_state(true, 80, 0);
	EXPECT_EQ(Olivia::effective_update_ms(), 3000u);
	EXPECT_EQ(Olivia::refresh_reason(), "bat");

	Olivia::set_power_state(true, 15, 0);
	EXPECT_EQ(Olivia::effective_update_ms(), 6000u);
	EXPECT_EQ(Olivia::refresh_reason(), "low");

	Olivia::set_power_state(false, -1, 2);
	EXPECT_EQ(Olivia::effective_update_ms(), 4000u);
	EXPECT_EQ(Olivia::refresh_reason(), "hot");

	//? Never faster than the user's interval
	Config::set("update_ms", 5000);
	Olivia::set_power_state(true, 80, 0);
	EXPECT_EQ(Olivia::effective_update_ms(), 5000u);

	Config::set("adaptive_refresh", false);
	Olivia::set_power_state(true, 10, 3);
	EXPECT_EQ(Olivia::effective_update_ms(), 5000u);
	EXPECT_EQ(Olivia::refresh_reason(), "");

	Config::set("update_ms", 2000);
	Config::set("adaptive_refresh", true);
	Olivia::set_power_state(false, -1, -1);
}

TEST(olivia, metrics_have_unique_keys) {
	std::vector<std::string> keys;
	for (const auto& m : Olivia::metrics) {
		for (const auto& k : keys) EXPECT_NE(k, m.key);
		keys.emplace_back(m.key);
	}
	EXPECT_GE(keys.size(), 20u);
}

TEST(olivia, session_rows_only_recorded_metrics) {
	Olivia::reset_session();
	Olivia::record("cpu_total", 10);
	Olivia::end_cycle();
	Olivia::record("cpu_total", 30);
	Olivia::end_cycle();
	const auto rows = Olivia::session_rows();
	ASSERT_FALSE(rows.empty());
	EXPECT_EQ(rows[0][0], "CPU total");
	EXPECT_EQ(rows[0][1], "30%");
	EXPECT_EQ(rows[0][2], "10%");
	EXPECT_EQ(rows[0][3], "20%");
	EXPECT_EQ(rows[0][4], "30%");
	for (const auto& r : rows) EXPECT_NE(r[0], "GPU temp"); // never recorded, must not appear
	Olivia::reset_session();
}

TEST(olivia, die_temp_rejects_gated_sensor_placeholders) {
	EXPECT_FALSE(Apple::plausible_die_temp(0.0));
	EXPECT_FALSE(Apple::plausible_die_temp(0.1));
	EXPECT_FALSE(Apple::plausible_die_temp(9.9));
	EXPECT_TRUE(Apple::plausible_die_temp(33.2));
	EXPECT_TRUE(Apple::plausible_die_temp(105.0));
	EXPECT_FALSE(Apple::plausible_die_temp(130.0));
}
