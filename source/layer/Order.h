/* Order.h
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

class Command;
class Engine;
class PlayerInfo;



// Enter in flight: the ship of the player goes to a thing and does there what fits, by the commands and the orders of
// the game itself. With Shift the ships that get the orders to the fleet do so. On a ship of the fleet it chooses who
// they are from then on. To be given only while the engine waits.
class Order {
public:
	// What there is to say of it, or why it cannot be done; nothing if that shows from what comes of it. The game is to
	// show next what is put in show. With Shift a ship of the fleet is chosen beside the others.
	static std::string Give(const Thing &thing, bool hasShift, Engine &engine, PlayerInfo &player, Command &show,
		const Wording::Words &words);
};
