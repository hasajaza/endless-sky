/* panels.h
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
#include "../../../../source/Panel.h"
#include "../../../../source/Point.h"

#include "../../../../source/SDL.h"

#include <string>
#include <vector>



// Panels to try the layer on. They stand in no namespace, as those of the game, for some compilers write the name of a
// class in one in another way.

// A screen that keeps what was done to it.
class Kept : public Panel {
public:
	void Draw() override {}

	// Everything that was typed, and where the last click was.
	const std::string &Typed() const { return typed; }
	const Point &Clicked() const { return clicked; }
	// Where the mouse went that nobody held a button of.
	const std::vector<Point> &Hovered() const { return hovered; }


protected:
	bool KeyDown(SDL_Keycode key, [[maybe_unused]] Uint16 mod, [[maybe_unused]] const Command &command,
		[[maybe_unused]] bool isNewPress) override
	{
		typed += static_cast<char>(key);
		return true;
	}
	bool Click(int x, int y, [[maybe_unused]] MouseButton button, [[maybe_unused]] int clicks) override
	{
		clicked = Point(x, y);
		return true;
	}
	bool Hover(int x, int y) override
	{
		// The game asks for the place in both ways.
		if(hoverPoint.Distance(Point(x, y)) < 1.)
			hovered.emplace_back(x, y);
		return true;
	}


private:
	std::string typed;
	Point clicked;
	std::vector<Point> hovered;
};

// One that has no name to say, and where something can be typed.
class Dialog : public Kept {
public:
	bool AcceptsInput() const override { return acceptsInput; }

	bool acceptsInput = false;
};

// It lies over another one for the looks.
class Veil : public Panel {
public:
	Veil() { SetTrapAllEvents(false); }
	void Draw() override {}
};

// The names that the layer has for them.
const std::string NAMES = "message \"screen: Kept\"\n\ttext \"Kept\"\nmessage \"screen: Dialog\"\n\ttext \"\"\n";
