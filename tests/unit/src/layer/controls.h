/* controls.h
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

#include "../../../../source/Command.h"
#include "../../../../source/SDL.h"

#include <string>



// Take over a controls profile of the game, as the game does. SDL knows its keys only once it has a screen, so it gets
// one that does not exist.
inline void LoadControls(const std::string &name)
{
	SDL_SetHint(SDL_HINT_VIDEODRIVER, "dummy");
	SDL_Init(SDL_INIT_VIDEO);
	Command::Init();
	Command::LoadSettings("../controls/" + name + ".txt", name);
}

// Ours.
const std::string SCREEN_READER = "Screen reader (WASD)";
