/* Channel.h
Copyright (c) 2026 by aradix85

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

Endless Sky is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program. If not, see <https://www.gnu.org/licenses/>.
*/

#pragma once

#include <chrono>
#include <future>
#include <memory>
#include <mutex>
#include <string>



// The way in for a program on this machine. Every connection carries one
// request: the other side sends it, closes its sending half, and gets one answer.
class Channel {
public:
	class Request {
	public:
		// The first line, and what comes after it.
		std::string kind;
		std::string body;
		std::chrono::steady_clock::time_point arrived;
		std::promise<std::string> answer;
	};


public:
	// Listen on this port of this machine only, on a thread of its own. The
	// thread goes on as long as the game, so it has a share in the channel.
	static std::shared_ptr<Channel> Open(const std::string &port);
	// What was asked since the last time, or nothing.
	std::unique_ptr<Request> Take();


private:
	// Leave a request for the game, and wait for its answer.
	std::string Ask(const std::string &text);


private:
	std::mutex handover;
	std::unique_ptr<Request> waiting;
};
