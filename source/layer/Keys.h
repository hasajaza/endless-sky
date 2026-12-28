/* Keys.h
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

#include "../Command.h"

#include "../SDL.h"



// The commands of the layer. They are commands of the game itself: a controls profile gives each its key, and the
// player can change it like any other.
class Keys {
public:
	// What a key does in a list. The game walks its own lists with these keys whatever the profile is, so ours as well.
	enum class Way {
		NONE,
		UP,
		DOWN,
		LEFT,
		RIGHT,
		ENTER
	};

	// Further than an arrow goes: to where the player is, and from group to group.
	enum class Leap {
		NONE,
		HOME,
		PREVIOUS,
		NEXT
	};


public:
	// The one of ours that has this key here, or nothing. Those that look around are for flight, and not with Control or
	// Alt: on a screen the arrows are the game's. With Shift that which selects a weapon in flight is ours as well.
	static Command Ours(SDL_Keycode key, Uint16 mod, bool isInFlight);
	static bool IsLook(const Command &command);
	// Whether the profile that is in use has a key for each of ours.
	static bool AreAllSet();
	// Whether a key does nothing by itself: it is held with another one, or changes the volume.
	static bool IsAside(SDL_Keycode key);
	// Whether a key only moves through what is there.
	static bool IsMovement(SDL_Keycode key);
	// Whether a key does something with the whole game, which no screen shows.
	static bool IsOfGame(SDL_Keycode key, Uint16 mod);
	// One that steers by hand, or aims with the mouse, for as long as it is held.
	static bool IsSteering(SDL_Keycode key);
	// Whether a key uses what is chosen, as the game has it for its lists and its buttons.
	static bool IsUse(SDL_Keycode key, Uint16 mod);
	// With Control or Alt it is another key.
	static Way WayOf(SDL_Keycode key, Uint16 mod);
	static Leap LeapOf(SDL_Keycode key, Uint16 mod);
	// Whether the map of the game chooses another exit with it as the end of the route.
	static bool IsLink(SDL_Keycode key);
	// Whether it asks which keys do something now: that for the help of the game, with Control.
	static bool IsHelp(SDL_Keycode key, Uint16 mod);
	// As a button of the game has it: with Shift a letter is a capital.
	static SDL_Keycode Typed(SDL_Keycode key, Uint16 mod);
};
