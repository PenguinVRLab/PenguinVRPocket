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

#include "stream_blank_frames.h"

#include <cstdio>

namespace stream_blank_frames
{
using std::chrono::duration_cast;
using std::chrono::milliseconds;

void account::start(clock::time_point now)
{
	if (started and now - last_frame > std::chrono::seconds(2) and frames == 0)
		window_start = now;
	if (not started)
	{
		started = true;
		window_start = now;
	}
	last_frame = now;
}

void account::not_submitted()
{
	++repeats_not_submitted;
}

void account::no_picture(reason why, clock::time_point now)
{
	start(now);
	++frames;
	++none[static_cast<int>(why)];
}

void account::picture(bool left, bool right, uint64_t frame_index, clock::time_point now)
{
	start(now);
	++frames;
	if (not left)
		++eye_missing[0];
	if (not right)
		++eye_missing[1];

	if (not have_index or frame_index != shown_index)
	{
		have_index = true;
		shown_index = frame_index;
		shown_since = now;
	}
	else
	{
		const auto held = duration_cast<milliseconds>(now - shown_since);
		if (held > longest_hold)
			longest_hold = held;
	}
}

std::optional<std::string> account::line(clock::time_point now)
{
	if (not started or now - window_start < std::chrono::seconds(1))
		return std::nullopt;

	const int blank = none[0] + none[1] + none[2] + none[3];
	const bool worth_saying = blank > 0 or eye_missing[0] > 0 or eye_missing[1] > 0 or longest_hold >= hold_worth_saying or repeats_not_submitted > 0;

	std::optional<std::string> result;
	if (worth_saying)
	{
		char text[320];
		std::snprintf(text,
		              sizeof(text),
		              "stream picture: %d frames in %.1f s; NO picture in %d (runtime asked for none %d, left eye had no frame %d, "
		              "right eye had no frame %d, ending %d); one eye empty: left %d, right %d; longest same picture %lld ms; "
		              "repeats left to the runtime (not submitted) %d",
		              frames,
		              duration_cast<milliseconds>(now - window_start).count() / 1000.0,
		              blank,
		              none[static_cast<int>(reason::not_asked)],
		              none[static_cast<int>(reason::left_no_frame)],
		              none[static_cast<int>(reason::right_no_frame)],
		              none[static_cast<int>(reason::shutting_down)],
		              eye_missing[0],
		              eye_missing[1],
		              static_cast<long long>(longest_hold.count()),
		              repeats_not_submitted);
		result = text;
	}

	window_start = now;
	frames = 0;
	for (int & n: none)
		n = 0;
	eye_missing[0] = eye_missing[1] = 0;
	repeats_not_submitted = 0;
	longest_hold = milliseconds{0};
	return result;
}
} // namespace stream_blank_frames
