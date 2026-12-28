/* Job.h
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
class Mission;
class PlayerInfo;



// One mission of the player, or one on offer: what it asks and what it gives, in words. The distances are those from
// where the player is.
class Job {
public:
	Job(const Mission &mission, const PlayerInfo &player, const DistanceMap &distance, const Wording::Words &words);

	// Whether it still leads somewhere.
	static bool IsOpen(const Mission &mission);
	// Where the player has to come before its end.
	static std::vector<Trail::Place> Stops(const Mission &mission);
	// Whether the route of the player comes past all of these and then to its end.
	static bool IsOnRoute(const Mission &mission, const PlayerInfo &player);

	// Its name, of what kind it is if that is only a colour, and why it cannot be taken, or not be ended yet.
	std::string Name(bool isOffered) const;
	std::string Payment() const;
	// What it takes along.
	std::string Load() const;
	// How much time there is for it, with what the trip leaves of that where the game knows how long it takes.
	std::string Deadline() const;
	// Whether it lies along the route of the player, which other missions lead to the same system, and to which of them
	// it lies on the way.
	std::string Along() const;

	// What it asks of the player at this place, with its name; or only what, if that is not its end. Or nothing.
	std::string Task(const Trail::Place &place) const;
	std::string Stop(const Trail::Place &place) const;


private:
	const Mission &mission;
	const PlayerInfo &player;
	const DistanceMap &distance;
	const Wording::Words &words;
};
