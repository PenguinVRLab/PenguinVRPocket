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

#include <exception>
#include <utility>

namespace utils
{
template <typename Work, typename Report>
bool contain_exceptions(Work && work, Report && report) noexcept
{
	const char * what = nullptr;
	try
	{
		std::forward<Work>(work)();
		return true;
	}
	catch (const std::exception & e)
	{
		try
		{
			report(e.what());
		}
		catch (...)
		{
		}
		return false;
	}
	catch (...)
	{
		what = "an exception that is not a std::exception";
	}
	try
	{
		report(what);
	}
	catch (...)
	{
	}
	return false;
}
} // namespace utils
