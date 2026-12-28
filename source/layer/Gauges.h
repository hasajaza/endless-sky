/* Gauges.h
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

#include "Read.h"
#include "Wording.h"

#include <string>
#include <vector>

class AmmoDisplay;
class Information;
class Outfit;
class PlayerInfo;



// What the display tells of the ship of the player, of its target and of where they are, as values. In flight also what
// is seen or known there without a number: how fast the ship goes, which way it points and how full it is. To be read
// only while the engine waits.
class Gauges {
public:
	// In flight first what a fight asks; on a planet, where the display stands beside the screen, first where that is.
	static std::vector<Read::Value> Look(const Information &display, const AmmoDisplay &weapons, const PlayerInfo &player,
		const Wording::Words &words);
	// Who the target is, by what the display says of it: also where it is out of sight, or that there is none. The player
	// has a ship.
	static std::string Target(const Information &display, const PlayerInfo &player, const Wording::Words &words);
	// A secondary weapon with its ammunition, if it needs any.
	static std::string Weapon(const Outfit &weapon, int ammo);
};
