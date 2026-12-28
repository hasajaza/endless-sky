/* BridgeWorld.h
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

#include <map>
#include <string>

class DataWriter;
class Fleet;
class Mission;
class Planet;
class PlayerInfo;
class System;



// The whole world as the game holds it now, plugins included, in the format of
// its own data files. It knows everything, also what the player does not.
class BridgeWorld {
public:
	// Every system with its exits, dangers, prices, planets and people, and every
	// mission with where it can start.
	static std::string Describe(const PlayerInfo &player);


private:
	static void Describe(DataWriter &out, const System &system, const PlayerInfo &player,
		const std::map<const Fleet *, std::string> &fleets);
	static void Describe(DataWriter &out, const Planet &planet, const System &system);
	static void Describe(DataWriter &out, const Mission &mission);
};
