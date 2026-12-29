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

#include "local_network.h"

#include "permissions.h"

#include <android/api-level.h>
#include <atomic>
#include <spdlog/spdlog.h>

namespace
{
constexpr const char * permission = "android.permission.ACCESS_LOCAL_NETWORK";

constexpr int first_api_level = 37;

enum state_t : int
{
	unknown = 0,
	granted = 1,
	not_asked = 2,
	asking = 3,
	refused_ = 4,
};

std::atomic<int> state{unknown};

bool device_needs_it()
{
	static const bool needs = android_get_device_api_level() >= first_api_level;
	return needs;
}
} // namespace

bool local_network::allowed()
{
	if (not device_needs_it())
		return true;

	int s = state.load();
	if (s == granted)
		return true;
	if (s == unknown)
	{
		const bool g = check_permission(permission);
		state.store(g ? granted : not_asked);
		spdlog::info("{} is {}", permission, g ? "granted" : "not granted");
		return g;
	}
	return false;
}

void local_network::ask()
{
	if (allowed())
		return;

	int expected = not_asked;
	if (not state.compare_exchange_strong(expected, asking))
		return;

	spdlog::info("Asking for {}: Android 17 needs it to find and reach the server on the local network", permission);
	request_permission(permission, [](bool g) {
		state.store(g ? granted : refused_);
		spdlog::info("{} {}", permission, g ? "granted" : "refused");
	});
}

bool local_network::refused()
{
	return state.load() == refused_;
}

void local_network::recheck()
{
	int expected = refused_;
	state.compare_exchange_strong(expected, unknown);
}
