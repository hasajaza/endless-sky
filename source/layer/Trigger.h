/* Trigger.h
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

#include <string>

class Command;
class Engine;
class PlayerInfo;



// The keys of the game that fire and scan. The ship of the player does it as long as they are held, and where nothing
// comes of it the game shows nothing, or shots that fall short.
class Trigger {
public:
	static bool IsOne(const Command &command);
	// Why nothing comes of this key, or nothing if something does. To be asked once the key is pressed and before the ship
	// does it, while the engine waits: a shot can take all the energy there is.
	static std::string Refusal(const Command &command, const Engine &engine, const PlayerInfo &player,
		const Wording::Words &words);
};
