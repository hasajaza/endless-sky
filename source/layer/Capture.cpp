/* Capture.cpp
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

#include "Capture.h"

#include "../Color.h"
#include "../Rectangle.h"
#include "../Screen.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <optional>

using namespace std;

namespace {
	template<class Part>
	void Add(vector<Part> &to, const vector<Part> &from, const Point &offset)
	{
		for(Part part : from)
		{
			part.x += offset.X();
			part.y += offset.Y();
			to.push_back(std::move(part));
		}
	}

	Picture::Place Place(const Rectangle &area)
	{
		return {area.Left(), area.Top(), area.Width(), area.Height()};
	}
}



Capture::Whole::Whole(int &depth)
	: depth(depth)
{
	++depth;
}



Capture::Whole::~Whole()
{
	--depth;
}



void Capture::Begin()
{
	pictures.clear();
	section = 0;
	On(nullptr);
}



void Capture::On(const Panel *panel)
{
	pictures.push_back({panel, {}});
	list.reset();
	isRow = false;
}



void Capture::Cover()
{
	pictures.back().isCover = true;
}



void Capture::Into(const RenderBuffer *buffer)
{
	filling = buffer ? &buffers[buffer] : nullptr;
	if(filling)
		*filling = Picture();
}



void Capture::Buffer(const RenderBuffer *buffer, const Rectangle &shown, const Point &middle)
{
	const Point offset = shown.Center() - middle;
	Picture from = buffers[buffer];
	for(Picture::Text &text : from.texts)
		text.isInSight = shown.Contains(Point(text.x, text.y) + offset);
	Picture &to = Current();
	Add(to.texts, from.texts, offset);
	Add(to.areas, from.areas, offset);
	Add(to.buttons, from.buttons, offset);
	Add(to.lists, from.lists, offset);
	Add(to.sprites, from.sprites, offset);
	Add(to.bars, from.bars, offset);
}



void Capture::Forget(const RenderBuffer *buffer)
{
	buffers.erase(buffer);
}



Capture::Whole Capture::Text(const string &text, const Point &corner, const Color &color, bool isPlaced)
{
	const float *red = color.Get();
	const float brightness = max({*red, *next(red), *next(red, 2)});
	// The game also draws what is empty, such as the name of a system that the player does not know: that tells something
	// only where the interface has a place for it. And what is black is the shadow of the same text that comes over it.
	if(!depth && (isPlaced || !text.empty()) && brightness > 0.f)
		Current().texts.push_back({round(corner.X()), round(corner.Y()), brightness, text, true, list, isRow,
			color.TrueName(), section});
	return Whole(depth);
}



Capture::Whole Capture::Explanation(const string &text)
{
	Current().explanation = text;
	return Whole(depth);
}



void Capture::Lit(const string &ship)
{
	Current().lit.push_back(ship);
}



void Capture::Area(const Rectangle &area, const Color &color)
{
	// What a dialog lays over all of the screen darkens the rest, and is no part of a list; nor is the side of a screen,
	// from top to bottom.
	if(!depth && area.Dimensions() == Screen::Dimensions())
		Cover();
	else if(!depth && area.Height() != Screen::Height())
		Current().areas.push_back({Place(area), color.TrueName()});
}



void Capture::Button(const string &label, char key, bool isActive, const Rectangle &area, bool isChosen)
{
	Current().buttons.push_back({Place(area), label, key, isActive, isChosen});
}



void Capture::List(const string &name, const Rectangle &area, bool isChosen, const Picture::Count &count)
{
	Current().lists.push_back({Place(area), name, isChosen, count});
}



void Capture::About(const optional<string> &list)
{
	this->list = list;
	++section;
}



void Capture::Row(bool isChosen)
{
	isRow = isChosen;
}



void Capture::Sprite(const string &name, const Rectangle &area, int number)
{
	Current().sprites.push_back({Place(area), name, list, number});
}



void Capture::Outline(const string &name, const Rectangle &area)
{
	Current().outlines.push_back({Place(area), name});
}



void Capture::Bar(const string &name, double value, const Rectangle &area)
{
	Current().bars.push_back({Place(area), name, value});
}



const Picture *Capture::Of(const Panel *panel) const
{
	const auto it = Find(panel);
	return it == pictures.end() ? nullptr : &it->picture;
}



vector<const Picture *> Capture::Under(const Panel *panel) const
{
	vector<const Picture *> found;
	for(auto it = Find(panel); it != pictures.end() && !it->isCover && it != pictures.begin(); )
	{
		--it;
		if(it->panel)
			found.push_back(&it->picture);
	}
	return found;
}



Picture &Capture::Current()
{
	return filling ? *filling : pictures.back().picture;
}



vector<Capture::Drawn>::const_iterator Capture::Find(const Panel *panel) const
{
	return ranges::find(pictures, panel, &Drawn::panel);
}
