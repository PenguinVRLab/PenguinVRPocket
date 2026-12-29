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

#include "stream.h"

#include "external_gamepad.h"
#include "wivrn_packets.h"

#include <algorithm>
#include <chrono>
#include <spdlog/spdlog.h>

#ifdef __ANDROID__
#include "android/external_gamepad_android.h"
#endif

using namespace wivrn;

namespace
{
constexpr int first_id = static_cast<int>(device_id::GAMEPAD_MENU_CLICK);

#define CHECK_WIRE(CONTROL, ID) \
	static_assert(static_cast<int>(device_id::ID) - first_id == static_cast<int>(external_gamepad::control::CONTROL))
CHECK_WIRE(menu, GAMEPAD_MENU_CLICK);
CHECK_WIRE(view, GAMEPAD_VIEW_CLICK);
CHECK_WIRE(a, GAMEPAD_A_CLICK);
CHECK_WIRE(b, GAMEPAD_B_CLICK);
CHECK_WIRE(x, GAMEPAD_X_CLICK);
CHECK_WIRE(y, GAMEPAD_Y_CLICK);
CHECK_WIRE(dpad_down, GAMEPAD_DPAD_DOWN_CLICK);
CHECK_WIRE(dpad_right, GAMEPAD_DPAD_RIGHT_CLICK);
CHECK_WIRE(dpad_up, GAMEPAD_DPAD_UP_CLICK);
CHECK_WIRE(dpad_left, GAMEPAD_DPAD_LEFT_CLICK);
CHECK_WIRE(shoulder_left, GAMEPAD_SHOULDER_LEFT_CLICK);
CHECK_WIRE(shoulder_right, GAMEPAD_SHOULDER_RIGHT_CLICK);
CHECK_WIRE(thumbstick_left, GAMEPAD_THUMBSTICK_LEFT_CLICK);
CHECK_WIRE(thumbstick_right, GAMEPAD_THUMBSTICK_RIGHT_CLICK);
CHECK_WIRE(trigger_left, GAMEPAD_TRIGGER_LEFT_VALUE);
CHECK_WIRE(trigger_right, GAMEPAD_TRIGGER_RIGHT_VALUE);
CHECK_WIRE(thumbstick_left_x, GAMEPAD_THUMBSTICK_LEFT_X);
CHECK_WIRE(thumbstick_left_y, GAMEPAD_THUMBSTICK_LEFT_Y);
CHECK_WIRE(thumbstick_right_x, GAMEPAD_THUMBSTICK_RIGHT_X);
CHECK_WIRE(thumbstick_right_y, GAMEPAD_THUMBSTICK_RIGHT_Y);
#undef CHECK_WIRE
static_assert(static_cast<int>(device_id::GAMEPAD_THUMBSTICK_RIGHT_Y) - first_id + 1 == external_gamepad::control_count);

bool is_gamepad_input(device_id id)
{
	return id >= device_id::GAMEPAD_MENU_CLICK and id <= device_id::GAMEPAD_THUMBSTICK_RIGHT_Y;
}
} // namespace

void scenes::stream::on_input_gamepad_raw_key(int32_t android_keycode, bool pressed)
{
	external_pad.key(android_keycode, pressed);
}

void scenes::stream::on_input_gamepad_raw_axes(const external_gamepad::android_axes & axes)
{
	external_pad.axes(axes);
}

void scenes::stream::poll_external_gamepad()
{
#ifdef __ANDROID__
	if (auto change = external_pad.poll_presence(std::chrono::steady_clock::now(), external_gamepad::android_pad_present))
		spdlog::info("external gamepad: {}", *change ? "connected, forwarded as the headset's gamepad" : "gone");
#endif
}

void scenes::stream::add_external_gamepad(from_headset::inputs & inputs)
{
	poll_external_gamepad();
	play_external_rumble();

	auto frame = external_pad.next_frame(is_gui_interactable(), instance.now());
	if (not frame)
		return;

	std::erase_if(inputs.values, [](const auto & value) { return is_gamepad_input(value.id); });
	for (size_t i = 0; i < external_gamepad::control_count; ++i)
		inputs.values.push_back({static_cast<device_id>(first_id + static_cast<int>(i)), frame->value[i], frame->last_change[i]});
}

bool scenes::stream::rumble_external_gamepad(const to_headset::haptics & haptics)
{
	if (not external_gamepad_present())
		return false;
	if (haptics.id != device_id::GAMEPAD_HAPTIC_LEFT and haptics.id != device_id::GAMEPAD_HAPTIC_RIGHT)
		return false;
	const auto motor = haptics.id == device_id::GAMEPAD_HAPTIC_LEFT ? external_gamepad::motor::large : external_gamepad::motor::small;
	external_rumble.set(motor, haptics.amplitude, haptics.duration, std::chrono::steady_clock::now());
	return true;
}

void scenes::stream::play_external_rumble()
{
	auto command = external_rumble.next(external_gamepad_present(), std::chrono::steady_clock::now());
#ifdef __ANDROID__
	if (command)
		external_gamepad::android_pad_rumble(*command);
#else
	(void)command;
#endif
}

bool scenes::stream::external_gamepad_present() const
{
	return external_pad.connected();
}
