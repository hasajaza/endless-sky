/* Channel.cpp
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

#include "Channel.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <csignal>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <array>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <utility>

using namespace std;

namespace {
	// After this the asker is told that the outcome is unknown.
	constexpr auto PATIENCE = chrono::seconds(120);
	// What is read at once.
	constexpr size_t PART = 4096;

#ifdef _WIN32
	using Socket = SOCKET;
	void Close(Socket socket) { closesocket(socket); }
#else
	using Socket = int;
	void Close(Socket socket) { close(socket); }
#endif

	string Receive(Socket from)
	{
		string text;
		array<char, PART> part{};
		while(true)
		{
			const int got = recv(from, part.data(), part.size(), 0);
			if(got <= 0)
				return text;
			text.append(part.data(), got);
		}
	}

	void Send(Socket to, string_view text)
	{
		while(!text.empty())
		{
			const int went = send(to, text.data(), static_cast<int>(text.size()), 0);
			if(went <= 0)
				return;
			text.remove_prefix(went);
		}
	}

	Socket Listen(const string &port)
	{
#ifdef _WIN32
		WSADATA data;
		if(WSAStartup(MAKEWORD(2, 2), &data))
			throw runtime_error("bridge: no network");
#else
		// To answer who has gone already would stop the game.
		signal(SIGPIPE, SIG_IGN);
#endif
		addrinfo wanted{};
		wanted.ai_family = AF_INET;
		wanted.ai_socktype = SOCK_STREAM;
		addrinfo *here = nullptr;
		if(getaddrinfo("127.0.0.1", port.c_str(), &wanted, &here))
			throw runtime_error("bridge: " + port + " is no port");
		const Socket door = socket(here->ai_family, here->ai_socktype, here->ai_protocol);
		const bool isOpen = !::bind(door, here->ai_addr, static_cast<int>(here->ai_addrlen)) && !listen(door, SOMAXCONN);
		freeaddrinfo(here);
		if(!isOpen)
			throw runtime_error("bridge: port " + port + " is taken");
		return door;
	}
}



shared_ptr<Channel> Channel::Open(const string &port)
{
	auto channel = make_shared<Channel>();
	thread([door = Listen(port), channel]
	{
		while(true)
		{
			const Socket session = accept(door, nullptr, nullptr);
			Send(session, channel->Ask(Receive(session)));
			Close(session);
		}
	}).detach();
	return channel;
}



unique_ptr<Channel::Request> Channel::Take()
{
	const scoped_lock lock(handover);
	return std::move(waiting);
}



string Channel::Ask(const string &text)
{
	auto request = make_unique<Request>();
	const size_t end = text.find('\n');
	request->kind = text.substr(0, end);
	if(end != string::npos)
		request->body = text.substr(end + 1);
	request->arrived = chrono::steady_clock::now();
	future<string> answer = request->answer.get_future();
	{
		const scoped_lock lock(handover);
		waiting = std::move(request);
	}
	if(answer.wait_for(PATIENCE) != future_status::ready)
		return "unknown: the game has not answered";
	try {
		return answer.get();
	}
	catch(const future_error &)
	{
		return "unknown: the game has closed";
	}
}
