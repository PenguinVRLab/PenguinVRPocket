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

#include <cerrno>
#include <exception>
#include <system_error>

namespace stream_connection_lost
{
inline bool is_lost(const std::error_code & code) noexcept
{
	if (code.category() != std::generic_category() and code.category() != std::system_category())
		return false;
	switch (code.value())
	{
		case EPIPE:
		case ECONNRESET:
		case ECONNABORTED:
		case ENOTCONN:
		case ESHUTDOWN:
		case ETIMEDOUT:
		case ENETDOWN:
		case ENETUNREACH:
		case EHOSTUNREACH:
		case ENETRESET:
		case EHOSTDOWN:
		case ENONET:
		case EPERM:
			return true;
		default:
			return false;
	}
}

inline bool is_lost(const std::exception & e) noexcept
{
	const auto * error = dynamic_cast<const std::system_error *>(&e);
	return error != nullptr and is_lost(error->code());
}
} // namespace stream_connection_lost
