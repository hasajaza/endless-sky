/* Questions.h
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

#include <string>

class DataWriter;
class Engine;
class PlayerInfo;
class UI;



// What the bridge can tell about the game, in the format of the game's own data
// files. Nothing here changes anything.
class Questions {
public:
	// The text as one token of a data file, which cannot hold a line break, nor
	// both kinds of quotes.
	static std::string Token(std::string text);
	// A line with only this name, if it is so.
	static void Flag(DataWriter &out, bool isSet, const std::string &name);
	// The panels from the bottom of the stack to the one that has the keys, each with everything
	// that was drawn on it in the last frame, as in Picture. Behind the name of
	// one that lies under the last and is in sight beside it stands "under":
	//   text <text> <x> <y> <brightness> <whether it is in sight> <name of its colour> <number of its part of the screen>,
	//     and the list that it is about, if the game tells, with "chosen" if it stands in the chosen row
	//   area <x> <y> <width> <height> <name of its colour>
	//   button <label> <key> <whether it works> <x> <y> <width> <height> <whether it is chosen>
	//   list <name> <x> <y> <width> <height> <whether the arrows go through it> <number of the row with the keys> <how
	//     many rows> <how many are chosen>, 0 where the game does not tell
	//   sprite <name> <x> <y> <width> <height> <number>, and that list
	//   outline <name> <x> <y> <width> <height>, of a ship
	//   bar <name> <fraction> <x> <y> <width> <height>
	static std::string Screen(const UI &ui);
	// The ship of the player, "self" with its place, and what is around it as the player may know it, from Around:
	//   planet, exit, enemy, other, wreck, asteroid, box, own, body <what is said of it> <to the east> <to the south>
	//     <whether that is a distance, or only a direction on the map>
	static std::string Near(const PlayerInfo &player, const Engine &engine);
};
