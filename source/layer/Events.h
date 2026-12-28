/* Events.h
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



// What changes by itself, or at a key that has no screen of its own. It finds the words; who holds it says them.
class Events {
public:
	// To be called every frame, with how it is now.
	std::vector<std::string> Step(bool isPausedNow, bool isFastForwardNow, const Wording::Words &words);


private:
	bool isPaused = false;
	bool isFastForward = false;
	std::string controls;
};
