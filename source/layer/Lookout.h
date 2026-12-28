/* Lookout.h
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

#include <string>
#include <vector>



// Goes through the things around the ship, one kind at a time. Nearest first; and as long as the player stays in a kind
// no thing in it changes its place: what comes is added at the end, and what is gone is skipped.
class Lookout {
public:
	// The player comes to another system, or back from another screen: the order is made anew.
	void Open();

	// Go to the next thing of this kind or to the one before it. Its text, or nothing at the end.
	std::string Go(const std::vector<Thing> &now, bool isForward, const Wording::Words &words);
	// Go to the next kind of which there is something, or to the one before it: its name, how many there are, and the
	// nearest one. Nothing at the end.
	std::string Turn(const std::vector<Thing> &now, bool isForward, const Wording::Words &words);
	// The game has chosen this one, by a key of its own: go on from there. Its text, if the player may know of it.
	std::string Follow(const std::vector<Thing> &now, const void *id, const Wording::Words &words);
	// The same text, but the player stays where she is.
	static std::string Tell(const std::vector<Thing> &now, const void *id, const Wording::Words &words);
	// The one that the player went to last, also if it is of another kind by now: an enemy that is disabled. Nothing if
	// it is gone, or if the order has to be made anew.
	const Thing *At(const std::vector<Thing> &now) const;
	// What is said of a thing, with where it is.
	static std::string Text(const Thing &thing, const Wording::Words &words);
	// That of what lies so far to the east and to the south.
	static std::string Direction(double x, double y, const Wording::Words &words);


private:
	// Go to the first kind of which there is something, from this one on in this direction.
	std::string Come(const std::vector<Thing> &now, int from, int step, const Wording::Words &words);
	const Thing *Find(const std::vector<Thing> &now, const void *id) const;
	// Add the things of this kind that are not in the order yet, nearest first.
	void Renew(const std::vector<Thing> &now);


private:
	bool isNew = true;
	Thing::Kind kind = Thing::Kind::PLANET;
	std::vector<const void *> order;
	// Where the player is in it.
	const void *at = nullptr;
};
