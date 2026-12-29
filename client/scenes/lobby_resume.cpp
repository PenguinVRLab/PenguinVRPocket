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

#include "lobby.h"

#include "stream.h"
#include "stream_resume.h"
#include "utils/i18n.h"

#include <spdlog/spdlog.h>

void scenes::lobby::resume_tick()
{
	const auto now = stream_resume::clock::now();

	if (next_scene)
	{
		if (next_scene->current_state() != scenes::stream::state::shutdown)
		{
			resume.on_session_live(now);
		}
		else
		{
			const bool was_resuming = resume.active();
			resume.on_session_ended(next_scene->exited_by_player(), now);
			if (resume.active())
			{
				auto why = next_scene->pop_stream_error();
				if (not was_resuming)
					spdlog::info("Session lost ({}): trying the same server again for up to {} minutes",
					             why.value_or("no reason given"),
					             stream_resume::give_up_after.count());
				next_scene.reset();
				current_tab = tab::server_list;
			}
		}
	}

	const bool busy = async_session.valid() or next_scene;

	if (resume.active() and not busy)
		async_error = resume.after_loss() ? _("Connection lost. Trying to reconnect...") : _("Server not reachable. Trying again...");

	switch (resume.tick(busy, now))
	{
		case stream_resume::action::connect:
			if (last_connect)
			{
				const auto data = *last_connect;
				resume_is_connecting = true;
				connect(data);
				resume_is_connecting = false;
			}
			else
				resume.cancel();
			break;

		case stream_resume::action::give_up:
			spdlog::info("No session in {} minutes: staying in the lobby", stream_resume::give_up_after.count());
			async_error = _("Could not reach the server.");
			break;

		case stream_resume::action::none:
			break;
	}
}

void scenes::lobby::resume_attempt_failed()
{
	if (not last_connect_automatic or resume.active())
		return;

	spdlog::info("The server could not be reached ({}): trying it again for up to {} minutes",
	             async_error.value_or("no reason given"),
	             stream_resume::give_up_after.count());
	resume.on_attempt_failed(stream_resume::clock::now());
}

void scenes::lobby::resume_on_focus()
{
	if (not async_error or async_session.valid() or next_scene or resume.active() or not last_connect_automatic or not last_connect)
		return;

	spdlog::info("In front again: trying the server again");
	resume.on_attempt_failed(stream_resume::clock::now());
}

