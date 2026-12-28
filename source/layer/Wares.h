/* Wares.h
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

#include "Trail.h"
#include "Wording.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

class Outfit;
class Planet;
class PlayerInfo;
class Ship;
class System;



// What the maps of the shops show, as far as the player may know it: where something is for sale, where it was mined,
// and where the player keeps it. The game only gives each system one colour, and that cannot tell two of these at once.
class Wares {
public:
	// One outfit or one model of a ship; or everything in such shops.
	struct Article {
		bool isShip = false;
		const Outfit *outfit = nullptr;
		const Ship *ship = nullptr;

		// Written out, for the same reason as that of a place.
		bool operator==(const Article &other) const
		{
			return isShip == other.isShip && outfit == other.outfit && ship == other.ship;
		}
	};


public:
	Wares(const PlayerInfo &player, const Article &article);

	// Its name, or nothing if it is everything.
	std::string Name() const;
	bool IsSold(const System &system) const;
	bool IsKept(const System &system) const;
	// Where it is for sale, mined and kept, each a group of its own, in no order.
	std::vector<Trail::Group> Places() const;
	// On which planets it is at this place in one of those groups, and how many are kept there.
	std::string About(const Trail::Group &group, const Trail::Place &place, const Wording::Words &words) const;


private:
	bool Sells(const Planet &planet) const;
	// Which of the planets there sells it the map does not tell, only which of them have such a shop.
	std::vector<const Planet *> Shops(const System &system) const;
	// In which system and on which planet how many are kept. A ship can be parked where it waits in space.
	std::map<std::pair<const System *, const Planet *>, int> Kept() const;


private:
	const PlayerInfo &player;
	Article article;
};
