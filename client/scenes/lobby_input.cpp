/*
 * WiVRn VR streaming
 * Copyright (C) 2026  Patrick Carey <patrickfcarey@gmail.com>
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

#include "lobby.h"

#include <algorithm>
#include <cmath>
#include <linux/input-event-codes.h>

namespace
{
constexpr float stick_deadzone = 0.2f;
constexpr float stick_cursor_speed = 900;
constexpr float dpad_cursor_speed = 600;
constexpr float stick_scroll_speed = 6;

float shape_axis(float value)
{
	float magnitude = std::abs(value);
	if (magnitude < stick_deadzone)
		return 0;
	float t = std::min(1.f, (magnitude - stick_deadzone) / (1 - stick_deadzone));
	return std::copysign(t * t, value);
}
} // namespace

void scenes::lobby::forward_external_input()
{
	std::lock_guard lock(external_input_lock);
	auto & in = external_input;

	if (not imgui_ctx)
	{
		in.move_x = in.move_y = 0;
		in.wheel_h = in.wheel_v = 0;
		in.escapes = 0;
		in.button.drop();
		return;
	}

	if (in.move_x != 0 or in.move_y != 0)
		imgui_ctx->external_pointer_move(in.move_x, in.move_y);
	in.move_x = in.move_y = 0;

	float dir_x = std::clamp<float>(in.hat_x + in.dpad_x + in.arrow_x, -1, 1);
	float dir_y = std::clamp<float>(in.hat_y + in.dpad_y + in.arrow_y, -1, 1);
	imgui_ctx->external_pointer_set_velocity(
	        shape_axis(in.stick_x) * stick_cursor_speed + dir_x * dpad_cursor_speed,
	        shape_axis(in.stick_y) * stick_cursor_speed + dir_y * dpad_cursor_speed);

	imgui_ctx->external_pointer_set_scroll_velocity(0, -shape_axis(in.scroll) * stick_scroll_speed);

	if (in.wheel_h != 0 or in.wheel_v != 0)
		imgui_ctx->external_pointer_scroll(in.wheel_h, in.wheel_v);
	in.wheel_h = in.wheel_v = 0;

	in.button.drain([&](bool pressed) { imgui_ctx->external_pointer_button(pressed); });

	for (; in.escapes > 0; --in.escapes)
		imgui_ctx->external_pointer_escape();
}

bool scenes::lobby::on_input_key_down(uint8_t key_code)
{
	std::lock_guard lock(external_input_lock);
	auto & in = external_input;
	switch (key_code)
	{
		case KEY_ENTER:
		case KEY_KPENTER:
		case KEY_SPACE:
			in.button.set(true);
			return true;
		case KEY_ESC:
		case KEY_BACK:
			in.escapes++;
			return true;
		case KEY_UP:
			in.arrow_y = -1;
			return true;
		case KEY_DOWN:
			in.arrow_y = 1;
			return true;
		case KEY_LEFT:
			in.arrow_x = -1;
			return true;
		case KEY_RIGHT:
			in.arrow_x = 1;
			return true;
		default:
			return false;
	}
}

bool scenes::lobby::on_input_key_up(uint8_t key_code)
{
	std::lock_guard lock(external_input_lock);
	auto & in = external_input;
	switch (key_code)
	{
		case KEY_ENTER:
		case KEY_KPENTER:
		case KEY_SPACE:
			in.button.set(false);
			return true;
		case KEY_ESC:
		case KEY_BACK:
			return true;
		case KEY_UP:
		case KEY_DOWN:
			in.arrow_y = 0;
			return true;
		case KEY_LEFT:
		case KEY_RIGHT:
			in.arrow_x = 0;
			return true;
		default:
			return false;
	}
}

bool scenes::lobby::on_input_mouse_move(float x, float y)
{
	std::lock_guard lock(external_input_lock);
	external_input.move_x += x;
	external_input.move_y += y;
	return true;
}

bool scenes::lobby::on_input_button_down(uint8_t button)
{
	std::lock_guard lock(external_input_lock);
	auto & in = external_input;
	if (button == 0)
		in.button.set(true);
	else if (button == 1)
		in.escapes++;
	return true;
}

bool scenes::lobby::on_input_button_up(uint8_t button)
{
	std::lock_guard lock(external_input_lock);
	auto & in = external_input;
	if (button == 0)
		in.button.set(false);
	return true;
}

bool scenes::lobby::on_input_scroll(float h, float v)
{
	std::lock_guard lock(external_input_lock);
	external_input.wheel_h += h;
	external_input.wheel_v += v;
	return true;
}

bool scenes::lobby::on_input_gamepad_button(gamepad_button button, bool pressed)
{
	std::lock_guard lock(external_input_lock);
	auto & in = external_input;
	switch (button)
	{
		case gamepad_button::a:
			in.button.set(pressed);
			break;
		case gamepad_button::b:
			if (pressed)
				in.escapes++;
			break;
		case gamepad_button::dpad_up:
			in.dpad_y = pressed ? -1 : 0;
			break;
		case gamepad_button::dpad_down:
			in.dpad_y = pressed ? 1 : 0;
			break;
		case gamepad_button::dpad_left:
			in.dpad_x = pressed ? -1 : 0;
			break;
		case gamepad_button::dpad_right:
			in.dpad_x = pressed ? 1 : 0;
			break;
		default:
			break;
	}
	return true;
}

bool scenes::lobby::on_input_gamepad_axes(float left_x, float left_y, float right_x, float right_y, float hat_x, float hat_y)
{
	std::lock_guard lock(external_input_lock);
	auto & in = external_input;
	in.stick_x = left_x;
	in.stick_y = left_y;
	in.scroll = right_y;
	in.hat_x = hat_x;
	in.hat_y = hat_y;
	return true;
}
