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

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace stream_stale_area
{
struct extent
{
	uint32_t width = 0;
	uint32_t height = 0;
	bool operator==(const extent &) const = default;
};

struct rect
{
	uint32_t x = 0;
	uint32_t y = 0;
	uint32_t width = 0;
	uint32_t height = 0;
	bool operator==(const rect &) const = default;
};

struct plan
{
	extent picture;
	extent render_area;
	std::array<rect, 2> wipe{};
	size_t wipe_count = 0;

	bool has_area() const
	{
		return render_area.width > 0 and render_area.height > 0;
	}
	bool has_picture() const
	{
		return picture.width > 0 and picture.height > 0;
	}
};

class tracker
{
	extent whole;
	std::vector<extent> holds;

public:
	tracker(size_t slots, extent whole) :
	        whole(whole), holds(slots, whole) {}

	plan draw(size_t slot, extent picture)
	{
		plan p;
		p.picture = {std::min(picture.width, whole.width), std::min(picture.height, whole.height)};
		extent & held = holds.at(slot);
		p.render_area = {std::max(held.width, p.picture.width), std::max(held.height, p.picture.height)};

		if (p.render_area.width > p.picture.width)
			p.wipe[p.wipe_count++] = {p.picture.width, 0, p.render_area.width - p.picture.width, p.render_area.height};

		if (p.render_area.height > p.picture.height and p.picture.width > 0)
			p.wipe[p.wipe_count++] = {0, p.picture.height, p.picture.width, p.render_area.height - p.picture.height};

		held = p.has_picture() ? p.picture : extent{};
		return p;
	}
};
} // namespace stream_stale_area
