/* Alarm.h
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

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>



// What is seen in flight and has no words of the game. It is said when it begins, and again only after it was gone
// for a while: an enemy looks at another ship for a moment, and shields go up and down around the same value.
class Alarm {
public:
	// Something that is to be seen now.
	struct Sign {
		// What it is, and of which ship or system if there can be more of them at a time.
		std::string name;
		const void *id = nullptr;
		std::string text;
		// What is said as soon as it is over, if anything.
		std::optional<std::string> over = std::nullopt;
		// The text is that of a ship that attacks. Those that begin shortly after another are said together.
		bool isAttack = false;
		// Said again and again as long as it is there: a missile that can destroy the ship.
		bool isUrgent = false;
	};


public:
	// To be called every frame, with all that is to be seen, the nearest attacker first; whether time stands still, and
	// then nothing gets older; and after how many frames something is new again, and how many lie between two attacks
	// that are said. What there is to say.
	std::vector<std::string> Step(const std::vector<Sign> &signs, bool isStill, int patience, int pause,
		const Wording::Words &words);


private:
	struct Known {
		int left = 0;
		bool isSaid = false;
		std::optional<std::string> over;
	};


private:
	std::map<std::pair<std::string, const void *>, Known> known;
	// How long attackers still wait for each other.
	int wait = 0;
};
