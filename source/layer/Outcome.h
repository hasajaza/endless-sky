/* Outcome.h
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
#include <vector>



// What comes of a key in flight, if nothing else tells it: what the ship does by itself from then on, or that nothing
// changed.
class Outcome {
public:
	// All that a key can change there without a word.
	struct State {
		// The targets, the ships that get the orders and the weapons.
		std::vector<const void *> chosen;
		// Where the ship goes by itself, if the game has no words for it.
		std::string course;
		bool isSteering = false;
		// How much is in sight, as a percentage.
		int zoom = 0;

		bool operator==(const State &) const = default;
	};


public:
	// A key was pressed.
	void Press();
	// Another screen opened: that is what came of it.
	void Open();
	// Whether something may still come of the last key.
	bool IsPending() const;
	// To be called every frame, with how it is now, and whether something was said since the key.
	std::string Step(const State &state, bool isAnswered, const Wording::Words &words);


private:
	State now;
	State before;
	// How often the engine still has to wait before all is done that the key does.
	int wait = 0;
};
