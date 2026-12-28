/* Questions.cpp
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

#include "Questions.h"

#include "../layer/Around.h"
#include "../DataWriter.h"
#include "../Engine.h"
#include "../layer/Layer.h"
#include "../Panel.h"
#include "../PlayerInfo.h"
#include "../Ship.h"
#include "../UI.h"

#include <algorithm>
#include <array>
#include <memory>
#include <optional>

using namespace std;

namespace {
	// What has a list behind it only if the game tells one.
	void Line(DataWriter &out, const string &kind, const string &name, const vector<double> &values,
		const vector<string> &names, const optional<string> &list, bool isChosen = false)
	{
		out.WriteToken(kind);
		out.WriteToken(Questions::Token(name));
		for(const double value : values)
			out.WriteToken(value);
		for(const string &it : names)
			out.WriteToken(it);
		if(list)
			out.WriteToken(*list);
		if(isChosen)
			out.WriteToken("chosen");
		out.Write();
	}

	void Drawn(DataWriter &out, const Picture &picture)
	{
		for(const Picture::Text &it : picture.texts)
			Line(out, "text", it.text, {it.x, it.y, it.brightness, it.isInSight ? 1. : 0.},
				{it.color.value_or(string()), to_string(it.section)}, it.list, it.isChosen);
		for(const Picture::Area &it : picture.areas)
			out.Write("area", it.x, it.y, it.width, it.height, it.color);
		for(const Picture::Button &it : picture.buttons)
			out.Write("button", Questions::Token(it.label), Questions::Token(string(1, it.key)), it.isActive ? 1 : 0,
				it.x, it.y, it.width, it.height, it.isChosen ? 1 : 0);
		for(const Picture::List &it : picture.lists)
			out.Write("list", it.name, it.x, it.y, it.width, it.height, it.isChosen ? 1 : 0, it.count.number,
				it.count.rows, it.count.chosen);
		for(const Picture::Sprite &it : picture.sprites)
			Line(out, "sprite", it.name, {it.x, it.y, it.width, it.height, static_cast<double>(it.number)}, {}, it.list);
		for(const Picture::Sprite &it : picture.outlines)
			out.Write("outline", it.name, it.x, it.y, it.width, it.height);
		for(const Picture::Bar &it : picture.bars)
			out.Write("bar", it.name, it.value, it.x, it.y, it.width, it.height);
	}

	// In the order of the kinds of Thing.
	const array KINDS = {"planet", "exit", "enemy", "other", "wreck", "asteroid", "box", "own", "body"};
	static_assert(KINDS.size() == static_cast<size_t>(Thing::Kind::BODY) + 1);
}



string Questions::Token(string text)
{
	ranges::replace_if(text, [](unsigned char c) { return c < ' '; }, ' ');
	ranges::replace(text, '`', '\'');
	return text;
}



void Questions::Flag(DataWriter &out, bool isSet, const string &name)
{
	if(isSet)
		out.Write(name);
}



string Questions::Screen(const UI &ui)
{
	DataWriter out;
	const Capture &capture = Layer::Get().capture;
	const shared_ptr<const Panel> screen = Layer::ScreenOf(ui);
	const vector<const Picture *> under = capture.Under(screen.get());
	for(const shared_ptr<Panel> &panel : ui.Stack())
	{
		const Picture *picture = capture.Of(panel.get());
		if(ranges::count(under, picture))
			out.Write("panel", Layer::NameOf(*panel), "under");
		else
			out.Write("panel", Layer::NameOf(*panel));
		out.BeginChild();
		if(picture)
			Drawn(out, *picture);
		out.EndChild();
		if(panel == screen)
			break;
	}
	return out.SaveToString();
}



string Questions::Near(const PlayerInfo &player, const Engine &engine)
{
	DataWriter out;
	const Ship *flagship = player.Flagship();
	const System *here = player.GetSystem();
	if(!flagship || !here)
		return out.SaveToString();

	Flag(out, engine.IsPaused(), "paused");
	out.Write("self", Token(flagship->GivenName()), flagship->Position().X(), flagship->Position().Y());
	out.BeginChild();
	out.Write("facing", flagship->Facing().AbsDegrees());
	out.Write("velocity", flagship->Velocity().X(), flagship->Velocity().Y());
	out.EndChild();
	for(const Thing &thing : Around::Look(engine, player, Layer::Words))
		out.Write(KINDS.at(static_cast<size_t>(thing.kind)), Token(thing.text), thing.x, thing.y, thing.hasDistance ? 1 : 0);
	return out.SaveToString();
}
