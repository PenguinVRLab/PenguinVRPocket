/*
 * WiVRn VR streaming
 * Copyright (C) 2026  Patrick Carey
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace stream_blank_frames
{
using clock = std::chrono::steady_clock;

enum class reason
{
	not_asked,
	left_no_frame,
	right_no_frame,
	shutting_down,
};

inline constexpr std::chrono::milliseconds hold_worth_saying{55};

inline bool runtime_reshows_discarded_frames(std::string_view runtime_name)
{
	return not runtime_name.starts_with("Monado");
}

class account
{
public:
	void no_picture(reason why, clock::time_point now);

	void picture(bool left, bool right, uint64_t frame_index, clock::time_point now);

	void not_submitted();

	std::optional<std::string> line(clock::time_point now);

private:
	void start(clock::time_point now);

	bool started = false;
	clock::time_point window_start{};
	int frames = 0;
	int none[4] = {};
	int eye_missing[2] = {};
	int repeats_not_submitted = 0;
	clock::time_point last_frame{};
	std::chrono::milliseconds longest_hold{0};

	bool have_index = false;
	uint64_t shown_index = 0;
	clock::time_point shown_since{};
};
} // namespace stream_blank_frames
