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

#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>

namespace wivrn
{
inline constexpr int tcp_keepalive_idle_s = 5;
inline constexpr int tcp_keepalive_interval_s = 2;
inline constexpr int tcp_keepalive_probes = 3;
inline constexpr unsigned int tcp_user_timeout_ms = 15'000;

inline int enable_tcp_liveness(int fd)
{
	int accepted = 0;
	const int on = 1;
	accepted += setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, &on, sizeof(on)) == 0;
	accepted += setsockopt(fd, IPPROTO_TCP, TCP_KEEPIDLE, &tcp_keepalive_idle_s, sizeof(tcp_keepalive_idle_s)) == 0;
	accepted += setsockopt(fd, IPPROTO_TCP, TCP_KEEPINTVL, &tcp_keepalive_interval_s, sizeof(tcp_keepalive_interval_s)) == 0;
	accepted += setsockopt(fd, IPPROTO_TCP, TCP_KEEPCNT, &tcp_keepalive_probes, sizeof(tcp_keepalive_probes)) == 0;
	accepted += setsockopt(fd, IPPROTO_TCP, TCP_USER_TIMEOUT, &tcp_user_timeout_ms, sizeof(tcp_user_timeout_ms)) == 0;
	return accepted;
}
} // namespace wivrn
