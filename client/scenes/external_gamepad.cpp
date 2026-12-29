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

#include "external_gamepad.h"

#include <algorithm>
#include <cmath>

namespace external_gamepad
{
namespace
{
constexpr size_t index(control c)
{
	return static_cast<size_t>(c);
}

constexpr float hat_threshold = 0.5f;
constexpr float rest_threshold = 0.1f;

float clean(float v, float low, float high)
{
	if (std::isnan(v))
		return 0;
	return std::clamp(v, low, high);
}

float further(float a, float b)
{
	return std::abs(b) > std::abs(a) ? b : a;
}

float stick_y(float android_y)
{
	return wire_stick_y_positive_down ? android_y : -android_y;
}

bool is_stick(size_t i)
{
	return i >= index(control::thumbstick_left_x);
}

std::optional<control> click_control(int32_t android_keycode)
{
	switch (android_keycode)
	{
		case android_key::button_a:
			return control::a;
		case android_key::button_b:
			return control::b;
		case android_key::button_x:
			return control::x;
		case android_key::button_y:
			return control::y;
		case android_key::button_l1:
			return control::shoulder_left;
		case android_key::button_r1:
			return control::shoulder_right;
		case android_key::button_thumbl:
			return control::thumbstick_left;
		case android_key::button_thumbr:
			return control::thumbstick_right;
		case android_key::button_start:
			return control::menu;
		case android_key::button_select:
			return control::view;
		case android_key::dpad_up:
			return control::dpad_up;
		case android_key::dpad_down:
			return control::dpad_down;
		case android_key::dpad_left:
			return control::dpad_left;
		case android_key::dpad_right:
			return control::dpad_right;
		default:
			return std::nullopt;
	}
}
} // namespace

key_result pad::key(int32_t android_keycode, bool pressed)
{
	std::lock_guard lock(mutex);

	if (android_keycode == android_key::button_mode)
		return key_result::reserved;

	if (android_keycode == android_key::button_l2)
	{
		l2_down = pressed;
		return key_result::forwarded;
	}
	if (android_keycode == android_key::button_r2)
	{
		r2_down = pressed;
		return key_result::forwarded;
	}

	if (auto c = click_control(android_keycode))
	{
		key_down[index(*c)] = pressed;
		return key_result::forwarded;
	}
	return key_result::unknown;
}

void pad::axes(const android_axes & a)
{
	std::lock_guard lock(mutex);
	last_axes = a;
}

void pad::set_connected(bool connected)
{
	std::lock_guard lock(mutex);
	if (is_connected and not connected)
	{
		key_down = {};
		l2_down = false;
		r2_down = false;
		last_axes = {};
		muted = {};
		release_owed = sent_any;
	}
	is_connected = connected;
}

bool pad::connected() const
{
	std::lock_guard lock(mutex);
	return is_connected;
}

std::optional<bool> pad::poll_presence(std::chrono::steady_clock::time_point now, const std::function<bool()> & ask)
{
	{
		std::lock_guard lock(mutex);
		if (next_presence_poll and now < *next_presence_poll)
			return std::nullopt;
		next_presence_poll = now + presence_poll_interval;
	}

	const bool present = ask();
	if (present == connected())
		return std::nullopt;
	set_connected(present);
	return present;
}

std::array<float, control_count> pad::current() const
{
	std::array<float, control_count> v{};

	for (size_t i = 0; i < index(control::trigger_left); ++i)
		v[i] = key_down[i] ? 1 : 0;

	const float hat_x = clean(last_axes.hat_x, -1, 1);
	const float hat_y = clean(last_axes.hat_y, -1, 1);
	if (hat_x < -hat_threshold)
		v[index(control::dpad_left)] = 1;
	if (hat_x > hat_threshold)
		v[index(control::dpad_right)] = 1;
	if (hat_y < -hat_threshold)
		v[index(control::dpad_up)] = 1;
	if (hat_y > hat_threshold)
		v[index(control::dpad_down)] = 1;

	v[index(control::trigger_left)] = std::max({clean(last_axes.ltrigger, 0, 1), clean(last_axes.brake, 0, 1), l2_down ? 1.f : 0.f});
	v[index(control::trigger_right)] = std::max({clean(last_axes.rtrigger, 0, 1), clean(last_axes.gas, 0, 1), r2_down ? 1.f : 0.f});

	v[index(control::thumbstick_left_x)] = clean(last_axes.x, -1, 1);
	v[index(control::thumbstick_left_y)] = stick_y(clean(last_axes.y, -1, 1));
	v[index(control::thumbstick_right_x)] = clean(further(last_axes.z, last_axes.rx), -1, 1);
	v[index(control::thumbstick_right_y)] = stick_y(clean(further(last_axes.rz, last_axes.ry), -1, 1));

	return v;
}

std::optional<frame> pad::next_frame(bool taken, int64_t now)
{
	std::lock_guard lock(mutex);

	std::array<float, control_count> v{};

	if (is_connected)
	{
		const auto held = current();

		if (was_taken and not taken)
		{
			for (size_t i = 0; i < control_count; ++i)
				muted[i] = not is_stick(i) and held[i] > rest_threshold;
		}
		was_taken = taken;
		release_owed = false;

		if (not taken)
		{
			for (size_t i = 0; i < control_count; ++i)
			{
				if (muted[i] and held[i] <= rest_threshold)
					muted[i] = false;
				v[i] = muted[i] ? 0 : held[i];
			}
		}
	}
	else
	{
		was_taken = false;
		if (not release_owed)
			return std::nullopt;
		release_owed = false;
	}

	for (size_t i = 0; i < control_count; ++i)
	{
		if (not sent_any or sent.value[i] != v[i])
			sent.last_change[i] = now;
		sent.value[i] = v[i];
	}
	sent_any = is_connected;
	return sent;
}

void rumble::set(motor m, float amplitude, std::chrono::nanoseconds duration, time_point now)
{
	const float a = clean(amplitude, 0, 1);
	const auto level = a > 0 ? std::max<long>(1, std::lround(a * 255)) : 0;
	const auto lasts = std::clamp<std::chrono::nanoseconds>(duration, std::chrono::nanoseconds{0}, rumble_longest);

	std::lock_guard lock(mutex);
	auto & w = wanted[static_cast<size_t>(m)];
	if (level == 0)
		w.until = std::min(w.until, now + rumble_slack);
	else
		w = {static_cast<uint8_t>(level), now + lasts + rumble_slack};
}

std::optional<rumble_command> rumble::next(bool pad_connected, time_point now)
{
	std::lock_guard lock(mutex);

	std::array<uint8_t, 2> want{};
	for (size_t i = 0; i < want.size(); ++i)
	{
		if (not pad_connected or now >= wanted[i].until)
			wanted[i] = {};
		want[i] = wanted[i].level;
	}

	constexpr std::array<uint8_t, 2> silence{};
	if (want == playing)
	{
		if (want == silence or now < told + rumble_shot - rumble_refresh)
			return std::nullopt;
	}
	else if (want != silence and playing != silence and now < told + rumble_spacing)
		return std::nullopt;

	playing = want;
	told = now;
	return rumble_command{want, want == silence ? std::chrono::milliseconds{0} : rumble_shot};
}
} // namespace external_gamepad
