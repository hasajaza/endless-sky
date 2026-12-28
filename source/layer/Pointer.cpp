/* Pointer.cpp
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

#include "Pointer.h"

#include "../Screen.h"
#include "../UI.h"

#include "../SDL.h"

#include <algorithm>
#include <cmath>
#include <tuple>
#include <utility>

using namespace std;

namespace {
	// The game takes the place of the mouse, and leaves out what is behind the comma once it knows the zoom.
	pair<mouse_pos_t, mouse_pos_t> Mouse(const Point &point)
	{
		const auto Raw = [](double distance) {
			return static_cast<mouse_pos_t>(ceil(round(distance) * Screen::Zoom() / 100.));
		};
		const Point place = point - Screen::TopLeft();
		return {Raw(place.X()), Raw(place.Y())};
	}
}



const optional<Point> &Pointer::At() const
{
	return at;
}



bool Pointer::IsBehind() const
{
	return isBehind;
}



Picture Pointer::Explain(const Picture::Place &place, bool isBehind, const Panel &panel, const Capture &capture, UI &ui)
{
	this->isBehind = isBehind;
	// In the middle, but at least a point inside: the font rounds the place of a text.
	Move(Point(place.x + max(1., place.width / 2.), place.y + max(1., place.height / 2.)), ui);
	ui.DrawAll();
	Picture shown = *capture.Of(&panel);
	this->isBehind = false;
	// Where nothing is.
	Move(2. * Screen::TopLeft(), ui);
	at.reset();
	ui.DrawAll();
	return shown;
}



void Pointer::Click(const Point &point, UI &ui)
{
	SDL_Event event{};
	event.type = SDL_MOUSEBUTTONDOWN;
	event.button.button = SDL_BUTTON_LEFT;
	event.button.clicks = 1;
	tie(event.button.x, event.button.y) = Mouse(point);
	ui.Handle(event);
}



void Pointer::Move(const Point &point, UI &ui)
{
	at = point;
	ui.SetHoverPoint();

	SDL_Event event{};
	event.type = SDL_MOUSEMOTION;
	tie(event.motion.x, event.motion.y) = Mouse(point);
	ui.Handle(event);
}
