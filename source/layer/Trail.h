/* Trail.h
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

#include <cstddef>
#include <vector>

class Government;
class Mission;
class Planet;
class System;



// Goes through the places on the map as through a tree: along the places of one level, into a system and out again. It
// knows them only by what the game has for them, and looks at none.
class Trail {
public:
	// In the order in which the player goes through them: first those of the whole map, then those inside a system.
	enum class Kind {
		MISSIONS,
		ROUTE,
		SYSTEMS,
		JOBS,
		GOVERNMENTS,
		// Those of a map of the shops: where an article is for sale or where any shop is, and where the player has it.
		FOR_SALE,
		SHIPYARDS,
		OUTFITTERS,
		MINED,
		STORED,
		PARKED,
		// Those of the job board: where each job on offer leads, and each mission of the player: those that come only once,
		// and the others.
		OFFERED,
		STORIES,
		TAKEN,
		// Where such a one has to stop on the way.
		STOPS,
		ASKED,
		PLANETS,
		EXITS
	};

	struct Place {
		const System *system = nullptr;
		// The planet in it that this is about, if it is about one.
		const Planet *planet = nullptr;
		// Or only this mission there.
		const Mission *mission = nullptr;
		// Or everything of this government, of which that system is the nearest.
		const Government *government = nullptr;

		// Written out, for the library of the compiler stumbles over the one that it makes itself for pointers side by side.
		bool operator==(const Place &other) const
		{
			return system == other.system && planet == other.planet && mission == other.mission
				&& government == other.government;
		}
	};

	// Those of one kind, in their order.
	struct Group {
		Kind kind = Kind::SYSTEMS;
		std::vector<Place> places;

		bool operator==(const Group &) const = default;
	};


public:
	// The map opens with these, at the first of them.
	void Open(const std::vector<Group> &groups);
	// The map has these now. The player stays where she is; if that is there no more, at that system among all others.
	void Renew(const std::vector<Group> &groups);
	// Back out of every system, to the first group from this kind on that has this one.
	void To(const System *system, Kind from);
	// To this planet in the system where the player has just gone into, or back out if it is not there.
	void To(const Planet *planet);
	// Back out of every system, to this mission if it is there.
	void To(const Mission *mission);

	// Go to the next place or to the one before it, also when that is in another group. Nothing at the end.
	void Go(bool isForward);
	// Go to the first place of the next group, or of the one before. Nothing at the end.
	void Turn(bool isForward);
	// Go into the place where the player is, to the first of these. Nothing if there are none.
	void Into(const std::vector<Group> &groups);
	// Go back out to where she came from.
	void Out();

	bool IsEmpty() const;
	const Group &Here() const;
	const Place &At() const;
	// Which one of its group that is, from 0.
	std::size_t Number() const;
	// The place that the player has gone into, or nothing.
	const Place *Inside() const;
	// Whether the player is at an exit that leads to where nobody knows, a wormhole: that has no other system.
	bool IsAtUnknown() const;


private:
	// What lies side by side, and where the player is in it.
	struct Level {
		std::vector<Group> groups;
		std::size_t group = 0;
		std::size_t place = 0;
	};


private:
	// Go to this place in the group of this kind, if it is there.
	static bool Find(Level &level, const Place &place, Kind kind);


private:
	// Those of the map itself, and then those of each system that the player has gone into.
	std::vector<Level> levels;
};
