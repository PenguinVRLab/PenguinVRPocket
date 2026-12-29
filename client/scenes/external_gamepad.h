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

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>

namespace external_gamepad
{
enum class control : uint8_t
{
	menu,
	view,
	a,
	b,
	x,
	y,
	dpad_down,
	dpad_right,
	dpad_up,
	dpad_left,
	shoulder_left,
	shoulder_right,
	thumbstick_left,
	thumbstick_right,
	trigger_left,
	trigger_right,
	thumbstick_left_x,
	thumbstick_left_y,
	thumbstick_right_x,
	thumbstick_right_y,
};

inline constexpr size_t control_count = 20;

inline constexpr bool wire_stick_y_positive_down = false;

namespace android_key
{
inline constexpr int32_t dpad_up = 19;
inline constexpr int32_t dpad_down = 20;
inline constexpr int32_t dpad_left = 21;
inline constexpr int32_t dpad_right = 22;
inline constexpr int32_t button_a = 96;
inline constexpr int32_t button_b = 97;
inline constexpr int32_t button_x = 99;
inline constexpr int32_t button_y = 100;
inline constexpr int32_t button_l1 = 102;
inline constexpr int32_t button_r1 = 103;
inline constexpr int32_t button_l2 = 104;
inline constexpr int32_t button_r2 = 105;
inline constexpr int32_t button_thumbl = 106;
inline constexpr int32_t button_thumbr = 107;
inline constexpr int32_t button_start = 108;
inline constexpr int32_t button_select = 109;
inline constexpr int32_t button_mode = 110;
} // namespace android_key

struct android_axes
{
	float x = 0;
	float y = 0;
	float z = 0;
	float rz = 0;
	float rx = 0;
	float ry = 0;
	float hat_x = 0;
	float hat_y = 0;
	float ltrigger = 0;
	float rtrigger = 0;
	float brake = 0;
	float gas = 0;
};

enum class key_result
{
	forwarded,
	reserved,
	unknown,
};

struct frame
{
	std::array<float, control_count> value{};
	std::array<int64_t, control_count> last_change{};
};

inline constexpr std::chrono::seconds presence_poll_interval{1};

class pad
{
public:
	key_result key(int32_t android_keycode, bool pressed);
	void axes(const android_axes & a);

	void set_connected(bool connected);
	bool connected() const;

	std::optional<bool> poll_presence(std::chrono::steady_clock::time_point now, const std::function<bool()> & ask);

	std::optional<frame> next_frame(bool taken, int64_t now);

private:
	std::array<float, control_count> current() const;

	mutable std::mutex mutex;

	bool is_connected = false;
	std::optional<std::chrono::steady_clock::time_point> next_presence_poll;
	bool release_owed = false;
	bool was_taken = false;

	std::array<bool, control_count> key_down{};
	bool l2_down = false;
	bool r2_down = false;
	android_axes last_axes;

	std::array<bool, control_count> muted{};
	frame sent;
	bool sent_any = false;
};

inline constexpr std::chrono::milliseconds rumble_shot{500};
inline constexpr std::chrono::milliseconds rumble_refresh{150};
inline constexpr std::chrono::milliseconds rumble_slack{60};
inline constexpr std::chrono::milliseconds rumble_spacing{30};
inline constexpr std::chrono::seconds rumble_longest{10};

enum class motor : uint8_t
{
	large,
	small,
};

struct rumble_command
{
	std::array<uint8_t, 2> level{};
	std::chrono::milliseconds duration{};
};

class rumble
{
public:
	using time_point = std::chrono::steady_clock::time_point;

	void set(motor m, float amplitude, std::chrono::nanoseconds duration, time_point now);

	std::optional<rumble_command> next(bool pad_connected, time_point now);

private:
	struct wish
	{
		uint8_t level = 0;
		time_point until{};
	};

	std::mutex mutex;
	std::array<wish, 2> wanted{};
	std::array<uint8_t, 2> playing{};
	time_point told{};
};
} // namespace external_gamepad
