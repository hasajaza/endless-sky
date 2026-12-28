/* Keys.cpp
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

#include "Keys.h"

#include <algorithm>
#include <cctype>
#include <utility>
#include <vector>

using namespace std;

namespace {
	vector<Command> All()
	{
		return {Command::READ_BACK, Command::READ_FORWARD, Command::WHERE, Command::PREVIOUS_VALUE, Command::NEXT_VALUE,
			Command::EXPLAIN, Command::NEXT_THING, Command::PREVIOUS_THING, Command::NEXT_KIND, Command::PREVIOUS_KIND,
			Command::GO_THERE};
	}

	bool IsAnother(Uint16 mod)
	{
		return mod & (KMOD_CTRL | KMOD_ALT | KMOD_GUI);
	}
}



Command Keys::Ours(SDL_Keycode key, Uint16 mod, bool isInFlight)
{
	const Command command(key);
	const bool canLook = isInFlight && !IsAnother(mod);
	for(const Command &ours : All())
		if(command.Has(ours) && (!IsLook(ours) || canLook))
			return ours;
	return canLook && (mod & KMOD_SHIFT) ? command.And(Command::SELECT) : Command();
}



bool Keys::IsLook(const Command &command)
{
	return command.Has(Command::NEXT_THING | Command::PREVIOUS_THING | Command::NEXT_KIND | Command::PREVIOUS_KIND
		| Command::GO_THERE);
}



bool Keys::AreAllSet()
{
	return ranges::all_of(All(), &Command::HasBinding);
}



bool Keys::IsAside(SDL_Keycode key)
{
	return (key >= SDLK_LCTRL && key <= SDLK_RGUI)
		|| key == SDLK_MUTE || key == SDLK_VOLUMEUP || key == SDLK_VOLUMEDOWN;
}



bool Keys::IsMovement(SDL_Keycode key)
{
	const Way way = WayOf(key, KMOD_NONE);
	return (way != Way::NONE && way != Way::ENTER)
		|| key == SDLK_HOME || key == SDLK_END || key == SDLK_PAGEUP || key == SDLK_PAGEDOWN;
}



bool Keys::IsOfGame(SDL_Keycode key, Uint16 mod)
{
	return Command(key).Has(Command::FULLSCREEN | Command::FASTFORWARD | Command::PERFORMANCE_DISPLAY)
		|| (key == SDLK_RETURN && (mod & KMOD_ALT));
}



bool Keys::IsSteering(SDL_Keycode key)
{
	return Command(key).Has(Command::FORWARD | Command::BACK | Command::LEFT | Command::RIGHT | Command::AFTERBURNER
		| Command::AUTOSTEER | Command::MOUSE_TURNING_HOLD | Command::AIM_TURRET_HOLD);
}



bool Keys::IsUse(SDL_Keycode key, Uint16 mod)
{
	return WayOf(key, mod) == Way::ENTER || key == SDLK_SPACE;
}



Keys::Way Keys::WayOf(SDL_Keycode key, Uint16 mod)
{
	if(IsAnother(mod))
		return Way::NONE;
	switch(key)
	{
	case SDLK_UP:
		return Way::UP;
	case SDLK_DOWN:
		return Way::DOWN;
	case SDLK_LEFT:
		return Way::LEFT;
	case SDLK_RIGHT:
		return Way::RIGHT;
	case SDLK_RETURN:
		return Way::ENTER;
	default:
		return Way::NONE;
	}
}



Keys::Leap Keys::LeapOf(SDL_Keycode key, Uint16 mod)
{
	if(IsAnother(mod))
		return Leap::NONE;
	return key == SDLK_HOME || key == SDLK_SPACE ? Leap::HOME : key == SDLK_PAGEUP ? Leap::PREVIOUS
		: key == SDLK_PAGEDOWN ? Leap::NEXT : Leap::NONE;
}



bool Keys::IsLink(SDL_Keycode key)
{
	return key == SDLK_TAB || Command(key).Has(Command::JUMP);
}



bool Keys::IsHelp(SDL_Keycode key, Uint16 mod)
{
	return Command(key).Has(Command::HELP) && (mod & KMOD_CTRL);
}



SDL_Keycode Keys::Typed(SDL_Keycode key, Uint16 mod)
{
	const auto letter = static_cast<unsigned char>(key);
	return (mod & KMOD_SHIFT) && cmp_equal(letter, key) ? toupper(letter) : key;
}
