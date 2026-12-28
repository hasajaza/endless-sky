/* Board.cpp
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

#include "Board.h"

#include "Around.h"
#include "Job.h"
#include "Keys.h"
#include "Loose.h"
#include "../Mission.h"
#include "../MissionPanel.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../System.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <ranges>

using namespace std;

namespace {
	using Kind = Trail::Kind;

	// How the jobs stand, for each kind of order that the game has: with the best first, and with the worst.
	const array BEST = {"layer: by name", "layer: best paid", "layer: nearest first", "layer: along first"};
	const array WORST = {"layer: from the end", "layer: worst paid", "layer: farthest first", "layer: along last"};
	static_assert(BEST.size() == static_cast<size_t>(PlayerInfo::CONVENIENT) + 1);
	static_assert(WORST.size() == BEST.size());
}



void Board::Open(MissionPanel &panel, bool isAtTop)
{
	this->panel = &panel;
	Course::Open(panel);
	Renew(isAtTop);
}



void Board::Follow(const Wording::Words & /* words */)
{
	if(selected != panel->Selected() || groups != Lists(panel->player))
		Renew(false);
}



optional<string> Board::Press(SDL_Keycode key, Uint16 mod, const string &refusal, const Wording::Words &words)
{
	if(Way().IsEmpty())
		return nullopt;
	string text;
	if(Keys::WayOf(key, mod) == Keys::Way::ENTER)
		text = Way().Inside() ? Go(mod & KMOD_SHIFT, refusal, words) : GoFromList(mod & KMOD_SHIFT, refusal, words);
	else if(Keys::LeapOf(key, mod) == Keys::Leap::HOME)
		Way().Open(groups);
	else if(!Walk(key, mod, words))
		return nullopt;
	Select();
	// The route may lead past other jobs than before.
	if(!Way().Inside())
		panel->player.SortAvailable();
	return text;
}



Read Board::Tell(const Picture &picture, const Wording::Words &words) const
{
	Read now = TellPlace(picture, words);
	now.Insert(ranges::find_if(now.values, &Read::Value::isButton), Room(picture, words));
	if(Way().IsEmpty() || Way().Inside())
		return now;
	now.explanation = Legend(picture);
	if(Way().Here().kind == Kind::OFFERED)
		now.title = Wording::Together({now.title, Order(words)});
	AddValues(now, words);
	for(const Trail::Group &group : groups)
	{
		const string list = Wording::Together({Map::Called(group.kind, words), to_string(group.places.size())});
		if(group.kind != Way().Here().kind && !group.places.empty())
			now.others.push_back(words("layer: other list", {{"<list>", list}}));
	}
	return now;
}



vector<Read::Value> Board::Room(const Picture &picture, const Wording::Words &words)
{
	// The map goes by behind it, with pictures of its own.
	Picture beside;
	beside.buttons = picture.buttons;
	beside.texts = picture.TextsIn("room");
	vector<Read::Value> room;
	for(const Loose &loose : Loose::In(beside, {}, words))
		room.push_back({loose.name, false, loose.text});
	return room;
}



vector<Trail::Group> Board::Lists(const PlayerInfo &player)
{
	const auto Place = [](const Mission &mission) -> Trail::Place {
		return {mission.Destination()->GetSystem(), mission.Destination(), &mission}; };
	Trail::Group offered = {Kind::OFFERED, {}};
	ranges::transform(player.AvailableJobs(), back_inserter(offered.places), Place);
	// The game puts those that come only once before the others as well, in one list.
	Trail::Group stories = {Kind::STORIES, {}};
	Trail::Group taken = {Kind::TAKEN, {}};
	for(const Mission &mission : player.Missions() | views::filter(&Mission::IsVisible))
		(mission.IsUnique() ? stories : taken).places.push_back(Place(mission));
	return {offered, stories, taken};
}



void Board::Renew(bool isAtTop)
{
	groups = Lists(panel->player);
	Way().Open(groups);
	if(const Mission *mission = panel->Selected(); mission && !isAtTop)
		Way().To(mission);
	Select();
}



void Board::Reorder(const string &value)
{
	PlayerInfo &player = panel->player;
	const auto it = ranges::find(BEST, value);
	const auto by = it == BEST.end() ? PlayerInfo::PAY : static_cast<PlayerInfo::SortType>(it - BEST.begin());
	// The game calls it ascending if the least comes first, but by name if A does.
	const bool isSame = player.GetAvailableSortType() == by;
	const auto type = isSame && player.ShouldSortAscending() ? PlayerInfo::ABC : by;
	while(player.GetAvailableSortType() != type)
		player.NextAvailableSortType();
	if(player.ShouldSortAscending() != isSame)
		player.ToggleSortAscending();
	groups = Lists(panel->player);
	Way().Open(groups);
	Select();
}



string Board::GoFromList(bool isAdded, const string &refusal, const Wording::Words &words)
{
	const Trail list = Way();
	// What is marked on the map stays there, also when nothing but the end is left.
	if(!list.At().mission->IsSatisfied(panel->player, true))
		Way().Into(Asked(words).Inside(list));
	string text;
	if(Way().Here().kind != Kind::STOPS)
	{
		Way() = list;
		text = Go(isAdded, refusal, words);
	}
	// No route leads to where the player is.
	else if(const Trail::Place stop = Way().At(); IsHere(*stop.system) && !stop.planet)
		text = Nearest({Kind::STOPS, {stop}}, words);
	// What the game writes on the map is about the end.
	else
		text = Go(isAdded, words("layer: no way to",
			{{"<names>", Around::NameOf(*stop.system, panel->player, words)}}), words);
	Way() = list;
	return text;
}



void Board::Select()
{
	// From the places behind it the picture goes along, and it stays what is selected.
	if(!Way().IsEmpty() && !Way().Inside())
		panel->Choose(*Way().At().mission);
	selected = panel->Selected();
}



string Board::Order(const Wording::Words &words) const
{
	const PlayerInfo &player = panel->player;
	const auto type = player.GetAvailableSortType();
	const bool isBest = player.ShouldSortAscending() == (type == PlayerInfo::ABC);
	return words((isBest ? BEST : WORST).at(type), {});
}



void Board::AddValues(Read &now, const Wording::Words &words) const
{
	const Trail::Place &place = Way().At();
	const Job job(*place.mission, panel->player, panel->distance, words);
	const Map map = Asked(words);
	vector<Trail::Place> stops = Job::Stops(*place.mission);
	map.Sort(stops);
	// What the game writes of it comes first, and what is not about the job begins with the route. None has a label, so
	// each has the name of a sentence about the same: where the jobs can stand in order by it, that of the order.
	now.Insert(ranges::find(now.values, ROUTE, &Read::Value::name),
		{{BEST.at(PlayerInfo::PAY), false, job.Payment()}, {BEST.at(PlayerInfo::SPEED), false, map.Far(*place.system)},
		{"layer: no space", false, job.Load()}, {"layer: too late", false, job.Deadline()},
		{BEST.at(PlayerInfo::CONVENIENT), false, job.Along()},
		{"layer: stops", false, stops.empty() ? string() : Nearest({Kind::STOPS, stops}, words)}});
	for(Read::Value &value : now.values | views::take_while([](const Read::Value &it) { return it.name != ROUTE; }))
	{
		value.isOfRow = true;
		// What a key changes there it says itself.
		value.isQuiet = true;
	}
}
