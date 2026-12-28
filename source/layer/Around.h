/* Around.h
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

#include "Thing.h"
#include "Wording.h"

#include <cstddef>
#include <map>
#include <string>
#include <vector>

class Body;
class Engine;
class Planet;
class PlayerInfo;
class Ship;
class System;



// What is in space around the ship of the player, as far as the player may know it: what the game draws, on the picture
// or on the radar, and what it tells of a thing that is chosen. The ships that fly along are there wherever they are,
// as in the list of them that the game draws. To be read only while the engine waits.
class Around {
public:
	// The places in what the player has chosen.
	static constexpr std::size_t SHIP = 0;
	static constexpr std::size_t ASTEROID = SHIP + 1;
	static constexpr std::size_t LANDING = ASTEROID + 1;
	static constexpr std::size_t SYSTEM = LANDING + 1;

	// The ship keeps a target that explodes, has jumped away, lands or is cloaked. Nothing reaches that.
	enum class Sight {
		HERE,
		DESTROYED,
		GONE
	};


public:
	static std::vector<Thing> Look(const Engine &engine, const PlayerInfo &player, const Wording::Words &words);
	// The ship, the asteroid and the place to land that the player has chosen, and the system for the next jump, each at
	// its place; nothing for what is not there.
	static std::vector<const void *> Chosen(const PlayerInfo &player);
	static Sight SightOf(const Ship &target, const PlayerInfo &player);
	static const std::string &NameOf(const Ship &ship);
	// As far as the player knows it.
	static std::string NameOf(const System &system, const PlayerInfo &player, const Wording::Words &words);
	// A plugin can name a system that it does not have, and an event can close one: then no map draws it.
	static bool IsOnMap(const System &system);
	// Whose the planet is, if it is not the government of its system.
	static std::string OwnerOf(const Planet &planet, const System &system);
	// The names of the ships that get the orders to the fleet, or nothing if all of them do.
	static std::string Commanded(const PlayerInfo &player);
	// By the colours of the radar. What flies with the player counts as its own.
	static Thing::Kind KindOf(const Ship &ship);
	// Whether the game draws it in its list of the fleet, with the bars that a ship has, wherever it is.
	static bool IsListed(const Ship &ship);
	// Whether it is one of the ships that the player has chosen to get the orders to the fleet.
	static bool IsCommanded(const Body &body, const PlayerInfo &player);

	// The ships that attack the fleet, nearest first.
	static std::vector<Thing> Attackers(const Engine &engine, const PlayerInfo &player, const Wording::Words &words);
	// The names of the ships that a mission is about; they blink on the radar.
	static std::vector<std::string> Wanted(const Engine &engine, const PlayerInfo &player);
	// What is seen of a ship: what the sparks on it tell, that it is too hot or has no energy left to move with, and that
	// it is cloaked. Each by the name of its sentence.
	static std::vector<std::string> Effects(const Ship &ship);
	// What keeps ships of the fleet from the jump that the player has begun, by the name of its sentence, each with the
	// names of those ships.
	static std::map<std::string, std::vector<std::string>> Obstacles(const Engine &engine, const PlayerInfo &player);
};
