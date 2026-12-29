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

namespace stream_resume
{
using clock = std::chrono::steady_clock;

inline constexpr std::chrono::milliseconds retry_interval{1500};
inline constexpr std::chrono::minutes fast_for{5};
inline constexpr std::chrono::seconds slow_retry_interval{15};
inline constexpr std::chrono::minutes give_up_after{60};
inline constexpr std::chrono::seconds stable_after{10};

enum class action
{
	none,
	connect,
	give_up,
};

class policy
{
public:
	void on_session_live(clock::time_point now);

	void on_session_ended(bool by_player, clock::time_point now);

	void on_attempt_failed(clock::time_point now);

	void cancel();

	action tick(bool busy, clock::time_point now);

	bool active() const
	{
		return resuming;
	}

	bool after_loss() const
	{
		return resuming and from_loss;
	}

private:
	bool live = false;
	clock::time_point live_since{};
	bool resuming = false;
	bool from_loss = false;
	clock::time_point fast_until{};
	clock::time_point deadline{};
	clock::time_point next_try{};
};
} // namespace stream_resume
