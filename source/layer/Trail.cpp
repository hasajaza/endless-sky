/* Trail.cpp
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

#include "Trail.h"

#include <algorithm>
#include <iterator>

using namespace std;

namespace {
	// A group of which there is nothing is passed over.
	vector<Trail::Group> Filled(vector<Trail::Group> groups)
	{
		erase_if(groups, [](const Trail::Group &group) { return group.places.empty(); });
		return groups;
	}
}



void Trail::Open(const vector<Group> &groups)
{
	levels = {{Filled(groups)}};
}



void Trail::Renew(const vector<Group> &groups)
{
	Level &map = levels.front();
	const Kind kind = map.groups[map.group].kind;
	const Place at = map.groups[map.group].places[map.place];
	map = {Filled(groups)};
	if(!Find(map, at, kind) && !Find(map, {at.system}, Kind::SYSTEMS))
		levels.resize(1);
}



void Trail::To(const System *system, Kind from)
{
	levels.resize(1);
	Level &map = levels.front();
	for(size_t i = 0; i < map.groups.size(); ++i)
	{
		// The route can pass a system more than once, and it is the last time that counts.
		const vector<Place> &places = map.groups[i].places;
		const auto place = ranges::find(places.rbegin(), places.rend(), system, &Place::system);
		if(map.groups[i].kind < from || place == places.rend())
			continue;
		map.group = i;
		map.place = static_cast<size_t>(places.rend() - place - 1);
		return;
	}
}



void Trail::To(const Planet *planet)
{
	Level &level = levels.back();
	for(const Group &group : level.groups)
	{
		const auto place = ranges::find(group.places, planet, &Place::planet);
		if(place != group.places.end() && Find(level, *place, group.kind))
			return;
	}
	Out();
}



void Trail::To(const Mission *mission)
{
	levels.resize(1);
	Level &map = levels.front();
	for(const Group &group : map.groups)
	{
		const auto place = ranges::find(group.places, mission, &Place::mission);
		if(place != group.places.end() && Find(map, *place, group.kind))
			return;
	}
}



void Trail::Go(bool isForward)
{
	Level &level = levels.back();
	const size_t count = level.groups[level.group].places.size();
	if(isForward && level.place + 1 < count)
		++level.place;
	else if(isForward)
		Turn(true);
	else if(level.place)
		--level.place;
	else if(level.group)
	{
		--level.group;
		level.place = level.groups[level.group].places.size() - 1;
	}
}



void Trail::Turn(bool isForward)
{
	Level &level = levels.back();
	if(isForward ? level.group + 1 == level.groups.size() : !level.group)
		return;
	level.group += isForward ? 1 : -1;
	level.place = 0;
}



void Trail::Into(const vector<Group> &groups)
{
	if(Level level = {Filled(groups)}; !level.groups.empty())
		levels.push_back(level);
}



void Trail::Out()
{
	if(levels.size() > 1)
		levels.pop_back();
}



bool Trail::IsEmpty() const
{
	return levels.front().groups.empty();
}



const Trail::Group &Trail::Here() const
{
	return levels.back().groups[levels.back().group];
}



const Trail::Place &Trail::At() const
{
	return Here().places[Number()];
}



size_t Trail::Number() const
{
	return levels.back().place;
}



const Trail::Place *Trail::Inside() const
{
	if(levels.size() == 1)
		return nullptr;
	const Level &over = *next(levels.rbegin());
	return &over.groups[over.group].places[over.place];
}



bool Trail::IsAtUnknown() const
{
	return Here().kind == Kind::EXITS && At().system == Inside()->system;
}



bool Trail::Find(Level &level, const Place &place, Kind kind)
{
	const auto group = ranges::find(level.groups, kind, &Group::kind);
	if(group == level.groups.end())
		return false;
	const auto it = ranges::find(group->places, place);
	if(it == group->places.end())
		return false;
	level.group = static_cast<size_t>(group - level.groups.begin());
	level.place = static_cast<size_t>(it - group->places.begin());
	return true;
}
