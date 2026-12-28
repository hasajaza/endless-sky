/* Here.h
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

#include "Wording.h"

#include <optional>
#include <string>
#include <vector>

class Engine;
class PlayerInfo;



// Where the ship of the player flies, what asks for the player there, and which way it goes on. To be asked only while
// the engine waits.
class Here {
public:
	// The system, whose it is, and whether time stands still there.
	static std::string Name(const Engine &engine, const PlayerInfo &player, const Wording::Words &words);
	// The planets here where the player has to land for a mission, if nothing else is left of it. Who flies along or
	// brings the cargo can still be on the way.
	static std::string Missions(const PlayerInfo &player, const Wording::Words &words);
	// All of it, and what the ship does by itself.
	static std::string Tell(Engine &engine, const PlayerInfo &player, const Wording::Words &words);
	// If the ship has just come into this system, or into space, and it is up to the player what happens now: why, as far
	// as the ship not going on by itself does not tell that already.
	static std::optional<std::vector<std::string>> Arrival(Engine &engine, const PlayerInfo &player,
		const Wording::Words &words);
};
