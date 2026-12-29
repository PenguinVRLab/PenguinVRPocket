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

#include "stream_connection_lost.h"

#include "stream.h"
#include "wivrn_sockets.h"

#include <spdlog/spdlog.h>

bool scenes::stream::is_connection_lost(const std::exception & e)
{
	const bool closed = dynamic_cast<const wivrn::socket_shutdown *>(&e) != nullptr;
	return closed or stream_connection_lost::is_lost(e);
}

void scenes::stream::leave_if_connection_lost(const std::exception & e)
{
	if (not is_connection_lost(e))
		throw;
	spdlog::warn("the connection to the server is gone ({}): leaving the stream", e.what());
	exit();
}

void scenes::stream::on_xr_event(const xr::event & event)
{
	try
	{
		on_xr_event_unguarded(event);
	}
	catch (const std::exception & e)
	{
		leave_if_connection_lost(e);
	}
}
