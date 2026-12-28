/* Route.h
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

#include <cstddef>
#include <string>
#include <vector>

class PlayerInfo;
class Ship;
class System;



// The route of the player, as far as the fuel goes and past which missions.
class Route {
public:
	// Where it goes, or nothing if there is none, or no ship to go along it.
	static std::string Tell(const PlayerInfo &player, const Wording::Words &words);
	// What there is to know of this jump of it, from 0: the map tells that by the colour of its line.
	static std::string Leg(std::size_t number, const PlayerInfo &player, const Wording::Words &words);
	// Whether the flagship has the fuel for all of it.
	static bool IsWithinReach(const PlayerInfo &player);
	// The planets there where the flagship can take fuel.
	static std::vector<std::string> Fuel(const System &system, const PlayerInfo &player);


private:
	// How many jumps of it this ship has the fuel for.
	static std::size_t Reach(const Ship &ship, const PlayerInfo &player);
};
