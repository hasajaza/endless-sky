/* Course.cpp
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

#include "Course.h"

#include "Around.h"
#include "../DistanceMap.h"
#include "Keys.h"
#include "../MapPanel.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "Route.h"
#include "../System.h"

#include <algorithm>
#include <utility>
#include <vector>

using namespace std;



void Course::Close(const MapPanel &map)
{
	if(this->map == &map)
		this->map = nullptr;
}



bool Course::IsOn(const Panel *panel) const
{
	return panel && panel == map;
}



bool Course::IsDrawn() const
{
	return false;
}



void Course::Open(MapPanel &map)
{
	this->map = &map;
}



Trail &Course::Way()
{
	return trail;
}



const Trail &Course::Way() const
{
	return trail;
}



Map Course::Asked(const Wording::Words &words) const
{
	return Map(map->player, map->distance, map->specialSystem, words);
}



bool Course::Walk(SDL_Keycode key, Uint16 mod, const Wording::Words &words)
{
	const Keys::Way way = Keys::WayOf(key, mod);
	const Keys::Leap leap = Keys::LeapOf(key, mod);
	if(way == Keys::Way::UP || way == Keys::Way::DOWN)
		trail.Go(way == Keys::Way::DOWN);
	else if(way == Keys::Way::RIGHT)
		trail.Into(Asked(words).Inside(trail));
	else if(way == Keys::Way::LEFT)
		trail.Out();
	else if(leap == Keys::Leap::HOME)
		trail.To(&map->playerSystem, Trail::Kind::SYSTEMS);
	else if(leap != Keys::Leap::NONE)
		trail.Turn(leap == Keys::Leap::NEXT);
	else
		return false;
	Look(trail.At().system);
	return true;
}



void Course::Look(const System *system) const
{
	map->selectedSystem = system;
	// What was chosen in the system before this one.
	map->selectedPlanet = nullptr;
	map->UpdateCache();
	map->CenterOnSystem(system);
}



bool Course::IsHere(const System &system) const
{
	return &system == &map->playerSystem && &system == map->RouteStart();
}



string Course::Go(bool isAdded, const string &refusal, const Wording::Words &words)
{
	PlayerInfo &player = map->player;
	// A government is no place.
	if(trail.At().government)
		return {};
	const System &system = *trail.At().system;
	if(!IsHere(system) && !map->distance.HasRoute(system))
	{
		const System *nearest = Asked(words).Towards(system);
		if(!nearest)
			return refusal;
		Trail there = trail;
		there.To(nearest, Trail::Kind::SYSTEMS);
		// The maps of the shops have only the places where something is.
		if(there.Here().kind != Trail::Kind::SYSTEMS)
			return refusal;
		trail = std::move(there);
		Look(nearest);
		return Wording::Sentences({refusal, words("layer: nearest", {})});
	}
	const Planet *landing = Asked(words).Landing(trail);
	const bool isAfter = isAdded && player.HasTravelPlan();
	// A planet in the system where the player is needs no route.
	if(trail.At().planet && IsHere(system) && !isAfter)
	{
		if(!landing || landing == player.GetPlanet())
			return {};
		player.SetTravelDestination(landing);
		return words("layer: land", {{"<name>", landing->DisplayName()}});
	}
	map->Select(&system, isAdded ? KMOD_SHIFT : KMOD_NONE);
	// From the end of the route no way may lead there.
	if(isAfter && player.TravelPlan().front() != &system)
		return words("layer: no way to", {{"<names>", Around::NameOf(system, player, words)}});
	player.SetTravelDestination(landing);
	return {};
}



Read Course::TellPlace(const Picture &picture, const Wording::Words &words) const
{
	Picture buttons;
	buttons.buttons = picture.buttons;
	buttons.lists.push_back({{}, {}, true});
	Read now(buttons, words);
	if(trail.IsEmpty())
	{
		AddRoute(now, words);
		return now;
	}
	const Map places = Asked(words);
	const Trail::Group &here = trail.Here();
	now.list = words("layer: systems", {});
	now.title = places.Title(trail);
	now.count = to_string(here.places.size());
	now.thing = places.Name(trail);
	now.row = Wording::Together({now.thing, places.About(trail),
		here.kind == Trail::Kind::ROUTE ? Route::Leg(trail.Number(), map->player, words) : string()});
	now.position = words("layer: position",
		{{"<number>", to_string(trail.Number() + 1)}, {"<count>", now.count}});
	if(!trail.At().government && (!IsHere(*trail.At().system) || trail.At().planet))
		now.uses = {words("layer: enter", {{"<use>", words("layer: plan", {})}})};
	if(ranges::any_of(places.Inside(trail), [](const Trail::Group &group) { return !group.places.empty(); }))
		now.uses.push_back(words("layer: into", {}));
	if(trail.Inside())
		now.uses.push_back(words("layer: out", {}));
	AddRoute(now, words);
	now.Insert(now.values.begin(), {{{}, false, Wording::Plain(Map::Description(trail, map->player))}});
	return now;
}



string Course::Nearest(const Trail::Group &group, const Wording::Words &words) const
{
	string place = words("layer: nowhere", {});
	if(!group.places.empty())
	{
		Trail nearest;
		nearest.Open({group});
		place = Asked(words).Name(nearest);
	}
	if(group.places.size() > 1)
		place = words("layer: several places", {{"<number>", to_string(group.places.size())}, {"<place>", place}});
	return words("layer: value", {{"<name>", Map::Called(group.kind, words)}, {"<value>", place}});
}



void Course::AddRoute(Read &now, const Wording::Words &words) const
{
	const string plan = Route::Tell(map->player, words);
	const string route = plan.empty() ? words("layer: no plan", {}) : plan;
	Read::Value value = {ROUTE, false, route};
	// It stands nowhere on the map, so the pointer would find something else.
	value.explanation = string();
	now.Insert(ranges::find_if(now.values, &Read::Value::isButton), {value});
	now.others = {words("layer: you are in", {{"<system>", map->playerSystem.DisplayName()}}), route};
}



string Course::Legend(const Picture &picture)
{
	vector<string> legend;
	for(const Picture::Text &text : picture.TextsIn("legend"))
		legend.push_back(Wording::Bare(text.text));
	return Wording::Together(legend);
}
