/* Help.h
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



// Which keys do something at this moment, in words. The buttons that stand on a screen tell theirs; all others stand in
// data/_ui/keys.txt, under the name of the screen or of what is to be seen there, with when they hold as the conditions
// of the game.
class Help {
public:
	// All of them, each a paragraph, on the screen with the first of these names. The others are those that a key goes on
	// to if that one has no use for it. What is to be seen is nothing in flight.
	static std::string Keys(std::vector<std::string> screens, const Read *now, const Wording::Words &words);
	// How to ask for these keys, and before it how to ask for the help of the game, if this screen has any.
	static std::string Ways(const std::string &screen, const Wording::Words &words);
};
