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

#include "stream_resume.h"

namespace stream_resume
{
void policy::on_session_live(clock::time_point now)
{
	if (not live)
	{
		live = true;
		live_since = now;
	}
}

void policy::on_session_ended(bool by_player, clock::time_point now)
{
	const bool was_live = live;
	live = false;

	if (by_player)
	{
		resuming = false;
		return;
	}
	if (not was_live)
		return;

	if (resuming and now - live_since < stable_after)
		return;

	resuming = true;
	from_loss = true;
	fast_until = now + fast_for;
	deadline = now + give_up_after;
	next_try = now;
}

void policy::on_attempt_failed(clock::time_point now)
{
	if (resuming)
		return;

	resuming = true;
	from_loss = false;
	fast_until = now + fast_for;
	deadline = now + give_up_after;
	next_try = now + retry_interval;
}

void policy::cancel()
{
	resuming = false;
}

action policy::tick(bool busy, clock::time_point now)
{
	if (not resuming)
		return action::none;
	if (live and now - live_since >= stable_after)
	{
		resuming = false;
		return action::none;
	}
	if (busy)
		return action::none;
	if (now >= deadline)
	{
		resuming = false;
		return action::give_up;
	}
	if (now < next_try)
		return action::none;
	next_try = now + (now < fast_until ? retry_interval : slow_retry_interval);
	return action::connect;
}
} // namespace stream_resume
