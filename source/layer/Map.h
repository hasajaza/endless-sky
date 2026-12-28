/* Map.h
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

#include <string>
#include <vector>

class DistanceMap;
class Government;
class Mission;
class Planet;
class PlayerInfo;
class System;



// What the map shows, as far as the player may know it: which places there are, and what is said of each. The distances
// are those that the map has, from where the player is.
class Map {
public:
	// The system that the map was opened for, if there is one, is drawn also when the player has not seen it.
	Map(const PlayerInfo &player, const DistanceMap &distance, const System *special, const Wording::Words &words);

	// Where the map has a pointer for one of the missions of the player.
	static std::vector<Trail::Place> Asking(const PlayerInfo &player);
	static bool IsAsking(const System &system, const PlayerInfo &player);

	// The places of the whole map, nearest first.
	std::vector<Trail::Group> Places() const;
	// By the number of jumps, and those to which no way is known last, by how far they lie.
	void Sort(std::vector<Trail::Place> &places) const;
	// What there is to go through inside this place.
	std::vector<Trail::Group> Inside(const Trail &trail) const;

	// The planet there that a ship which is sent to it lands on: one that was chosen, or of a mission of which nothing
	// but the landing is left; or nothing.
	const Planet *Landing(const Trail &trail) const;

	// Where to go first for a system that no way is known to: the nearest to it that the player can reach and has not been
	// to, for only there lies something new. Nothing if there is none.
	const System *Towards(const System &system) const;

	// What these places are called together, and what stands over those where the player is.
	static std::string Called(Trail::Kind kind, const Wording::Words &words);
	std::string Title(const Trail &trail) const;
	// How the place where the player is is known, and what else is said of it.
	std::string Name(const Trail &trail) const;
	std::string About(const Trail &trail) const;
	// How many jumps away it is, and in which direction.
	std::string Far(const System &system) const;
	// What the game writes of the planet or the mission where the player is, or nothing.
	static std::string Description(const Trail &trail, const PlayerInfo &player);


private:
	std::string NameOf(const System &system) const;
	// Every system that the map draws.
	std::vector<Trail::Place> Drawn() const;
	// Whose the systems and planets are that the player knows, each with the nearest of these systems; and those of one
	// government.
	std::vector<const Government *> Owners(const System &system) const;
	std::vector<Trail::Place> Governments() const;
	std::vector<Trail::Place> Of(const Government &government) const;
	// How many jumps away it is.
	std::string Jumps(const System &system) const;

	// The missions that ask something of the player there, and what that is, or how many there are.
	std::vector<const Mission *> Missions(const Trail::Place &place) const;
	std::string Tasks(const Trail::Place &place) const;
	// The jobs on offer that lead there, and whether none of them can be taken.
	std::string Jobs(const System &system) const;

	// The planets there, or the wormholes, that the game draws a card or a place to click on for.
	std::vector<const Planet *> Landings(const System &system, bool isWormhole) const;
	// Whether the map draws a line between them.
	bool IsLinked(const System &from, const System &to) const;
	// The systems that a line on the map goes to from there, and with a jump drive also those within its range.
	std::vector<Trail::Place> Exits(const System &from) const;
	std::string Exit(const Trail::Place &place, const System &from) const;
	// What the card of this planet draws, if it stands in this system.
	std::string Card(const Planet &planet, const System &system) const;


private:
	const PlayerInfo &player;
	const DistanceMap &distance;
	const System *special;
	const Wording::Words &words;
};
