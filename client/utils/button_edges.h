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

#pragma once

struct button_edges
{
	bool held = false;
	int pending = 0;

	void set(bool pressed)
	{
		if (pressed == held)
			return;
		held = pressed;
		++pending;
	}

	template <typename F>
	void drain(F && f)
	{
		for (; pending > 0; --pending)
			f(pending % 2 == 1 ? held : not held);
	}

	void drop()
	{
		pending = 0;
	}
};
