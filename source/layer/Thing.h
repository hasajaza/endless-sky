/* Thing.h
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



// One thing in space, as plain data. Around fills it, and Lookout goes through them.
struct Thing {
	// In the order in which the player goes through them.
	enum class Kind {
		PLANET,
		EXIT,
		ENEMY,
		OTHER,
		WRECK,
		ASTEROID,
		BOX,
		OWN,
		BODY
	};


	// Which one it is, for as long as it is there.
	const void *id = nullptr;
	Kind kind = Kind::BODY;
	// What is said of it, but for where it is.
	std::string text;
	// From the ship of the player: how far to the east and to the south, and how close by is there.
	double x = 0.;
	double y = 0.;
	double radius = 0.;
	// Another system, and what is there, is only a direction on the map; and not even that where x and y are nothing.
	bool hasDistance = true;
};
