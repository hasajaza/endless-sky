/* Map.cpp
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

#include "Map.h"

#include "Around.h"
#include "../DistanceMap.h"
#include "../GameData.h"
#include "../Government.h"
#include "Job.h"
#include "Lookout.h"
#include "../Mission.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../Point.h"
#include "../Ship.h"
#include "../ShipJumpNavigation.h"
#include "../StellarObject.h"
#include "../System.h"
#include "../Wormhole.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <ranges>
#include <set>
#include <tuple>

using namespace std;

namespace {
	using Kind = Trail::Kind;
	using Place = Trail::Place;

	// In the order of the kinds.
	const array KINDS = {"layer: missions", "layer: route group", "layer: systems", "layer: jobs",
		"layer: governments", "layer: for sale", "layer: shipyards", "layer: outfitters", "layer: mined", "layer: in storage",
		"layer: parked ships", "layer: jobs on offer", "layer: stories", "layer: your jobs", "layer: stops",
		"layer: missions", "layer: planets", "layer: exits"};
	static_assert(KINDS.size() == static_cast<size_t>(Kind::EXITS) + 1);

	const set<Kind> OF_THE_BOARD = {Kind::OFFERED, Kind::STORIES, Kind::TAKEN};

	// In the order of the friendliness of a planet.
	const array STANDINGS = {"layer: friendly", "layer: restricted", "layer: hostile", "layer: dominated"};
	static_assert(STANDINGS.size() == static_cast<size_t>(Planet::Friendliness::DOMINATED) + 1);

	void Add(vector<Place> &places, const Place &place)
	{
		if(place.system && ranges::find(places, place) == places.end())
			places.push_back(place);
	}

	string Direction(const System &from, const System &to, const Wording::Words &words)
	{
		const Point way = to.Position() - from.Position();
		return way ? Lookout::Direction(way.X(), way.Y(), words) : string();
	}

	// Clockwise from the north; the map counts down to the south.
	double Bearing(const System &from, const System &to)
	{
		const Point way = to.Position() - from.Position();
		const double angle = atan2(way.X(), -way.Y());
		return angle < 0. ? angle + 2. * numbers::pi : angle;
	}
}



Map::Map(const PlayerInfo &player, const DistanceMap &distance, const System *special, const Wording::Words &words)
	: player(player), distance(distance), special(special), words(words)
{
}



vector<Place> Map::Asking(const PlayerInfo &player)
{
	vector<Place> places;
	for(const Mission &mission : player.Missions() | views::filter(Job::IsOpen))
	{
		Add(places, {mission.Destination()->GetSystem(), mission.Destination()});
		for(const Place &stop : Job::Stops(mission))
			Add(places, {stop.system, stop.planet});
	}
	return places;
}



bool Map::IsAsking(const System &system, const PlayerInfo &player)
{
	const vector<Place> places = Asking(player);
	return ranges::find(places, &system, &Place::system) != places.end();
}



vector<Trail::Group> Map::Places() const
{
	vector<Place> missions = Asking(player);
	Sort(missions);
	vector<Place> route;
	if(player.Flagship())
		for(const System *system : player.TravelPlan() | views::reverse)
			route.push_back({system});
	vector<Place> systems = Drawn();
	Sort(systems);
	vector<Place> jobs;
	for(const Mission &job : player.AvailableJobs())
		Add(jobs, {job.Destination()->GetSystem()});
	Sort(jobs);
	return {{Kind::MISSIONS, missions}, {Kind::ROUTE, route}, {Kind::SYSTEMS, systems}, {Kind::JOBS, jobs},
		{Kind::GOVERNMENTS, Governments()}};
}



vector<Trail::Group> Map::Inside(const Trail &trail) const
{
	const System &system = *trail.At().system;
	const Kind kind = trail.Here().kind;
	if(const Government *government = trail.At().government)
		return {{Kind::SYSTEMS, Of(*government)}};
	// Nothing is inside a mission or a planet, nor known of a wormhole that the player has not been through.
	if(kind == Kind::ASKED || kind == Kind::PLANETS || trail.IsAtUnknown())
		return {};
	vector<Place> stops;
	if(OF_THE_BOARD.contains(kind))
		stops = Job::Stops(*trail.At().mission);
	Sort(stops);
	vector<Place> asked;
	if(const vector<const Mission *> missions = Missions({&system}); missions.size() > 1)
		for(const Mission *mission : missions)
		{
			const auto IsHere = [&system](const Planet *planet) { return planet->IsInSystem(&system); };
			const auto stop = ranges::find_if(mission->Stopovers(), IsHere);
			asked.push_back({&system, stop != mission->Stopovers().end() ? *stop
				: IsHere(mission->Destination()) ? mission->Destination() : nullptr, mission});
		}
	vector<Place> planets;
	for(const Planet *planet : Landings(system, false))
		planets.push_back({&system, planet});
	return {{Kind::STOPS, stops}, {Kind::ASKED, asked}, {Kind::PLANETS, planets}, {Kind::EXITS, Exits(system)}};
}



const Planet *Map::Landing(const Trail &trail) const
{
	const Place &place = trail.At();
	// Whoever goes to where a wormhole leads does not land on it there as well.
	if(trail.Here().kind == Kind::EXITS && !trail.IsAtUnknown())
		return nullptr;
	const auto IsLeft = [this, &place](const Mission &mission) {
		return Job::IsOpen(mission)
			&& (mission.Stopovers().contains(place.planet)
				|| (mission.Destination() == place.planet && mission.IsSatisfied(player, true))); };
	const bool isChosen = place.mission ? IsLeft(*place.mission)
		: trail.Here().kind != Kind::MISSIONS || ranges::any_of(player.Missions(), IsLeft);
	return place.planet && isChosen ? place.planet : nullptr;
}



const System *Map::Towards(const System &system) const
{
	const System *nearest = nullptr;
	const auto Gap = [&system](const System &from) { return from.Position().Distance(system.Position()); };
	for(const System *it : distance.Systems())
		if(!player.HasVisited(*it) && (!nearest || Gap(*it) < Gap(*nearest)))
			nearest = it;
	return nearest;
}



string Map::Called(Kind kind, const Wording::Words &words)
{
	return words(KINDS.at(static_cast<size_t>(kind)), {});
}



string Map::Title(const Trail &trail) const
{
	const string kind = Called(trail.Here().kind, words);
	// The stops of a mission are not in the system that it leads to.
	const Place *inside = trail.Here().kind == Kind::STOPS ? nullptr : trail.Inside();
	return inside ? words("layer: inside", {{"<group>", kind},
		{"<system>", inside->government ? inside->government->DisplayName() : NameOf(*inside->system)}}) : kind;
}



string Map::Name(const Trail &trail) const
{
	const Place &place = trail.At();
	const System &system = *place.system;
	switch(trail.Here().kind)
	{
	case Kind::GOVERNMENTS:
		return place.government->DisplayName();
	case Kind::OFFERED:
	case Kind::STORIES:
	case Kind::TAKEN:
		return Job(*place.mission, player, distance, words).Name(trail.Here().kind == Kind::OFFERED);
	case Kind::ASKED:
		return Job(*place.mission, player, distance, words).Task({&system, place.planet});
	case Kind::PLANETS:
		return Card(*place.planet, system);
	case Kind::EXITS:
		return Exit(place, *trail.Inside()->system);
	case Kind::ROUTE:
		return Wording::Together({NameOf(system), words("layer: on route", {{"<number>", to_string(trail.Number() + 1)}})});
	default:
		return Wording::Together({NameOf(system), Jumps(system)});
	}
}



string Map::About(const Trail &trail) const
{
	const Place &place = trail.At();
	const System &system = *place.system;
	const Kind kind = trail.Here().kind;
	const bool isExit = kind == Kind::EXITS;
	if(OF_THE_BOARD.contains(kind))
	{
		// Where no way is known the direction is all that tells where it is.
		const Job job(*place.mission, player, distance, words);
		return Wording::Together({job.Payment(), distance.HasRoute(system) ? Jumps(system) : Far(system), job.Deadline()});
	}
	if(kind == Kind::GOVERNMENTS || kind == Kind::ASKED || kind == Kind::PLANETS || (isExit && place.planet))
		return {};
	return Wording::Together({isExit ? string() : Direction(*player.GetSystem(), system, words),
		player.KnowsName(system) && !player.CanView(system) ? words("layer: unexplored", {}) : string(),
		&system == special ? words("layer: offered", {}) : string(),
		kind == Kind::STOPS ? Job(*place.mission, player, distance, words).Stop(place) : Tasks(place),
		kind == Kind::JOBS ? Jobs(system) : string()});
}



string Map::Far(const System &system) const
{
	return Wording::Together({Jumps(system), Direction(*player.GetSystem(), system, words)});
}



string Map::Description(const Trail &trail, const PlayerInfo &player)
{
	const Place &place = trail.At();
	if(place.mission)
		return place.mission->Description();
	return trail.Here().kind == Kind::PLANETS && player.HasVisited(*place.planet)
		? place.planet->Description().ToString() : string();
}



string Map::NameOf(const System &system) const
{
	return Around::NameOf(system, player, words);
}



void Map::Sort(vector<Place> &places) const
{
	const Point here = player.GetSystem()->Position();
	ranges::stable_sort(places, {}, [this, &here](const Place &place) {
		const System &system = *place.system;
		// During a jump the distances are those from where it goes.
		return tuple(&system != player.GetSystem(), !distance.HasRoute(system), distance.Days(system),
			here.Distance(system.Position())); });
}



vector<Place> Map::Drawn() const
{
	vector<Place> places;
	for(const System &system : GameData::Systems() | views::values)
		if(Around::IsOnMap(system) && (player.HasSeen(system) || &system == special))
			places.push_back({&system});
	return places;
}



vector<const Government *> Map::Owners(const System &system) const
{
	vector<const Government *> owners;
	if(player.CanView(system) && system.IsInhabited(player.Flagship()))
		owners.push_back(system.GetGovernment());
	for(const Planet *planet : Landings(system, false))
		if(planet->IsInhabited())
			owners.push_back(planet->GetGovernment());
	return owners;
}



vector<Place> Map::Governments() const
{
	vector<Place> systems = Drawn();
	Sort(systems);
	vector<Place> places;
	for(const Place &place : systems)
		for(const Government *government : Owners(*place.system))
			if(ranges::find(places, government, &Place::government) == places.end())
				places.push_back({place.system, nullptr, nullptr, government});
	return places;
}



vector<Place> Map::Of(const Government &government) const
{
	vector<Place> systems = Drawn();
	erase_if(systems, [this, &government](const Place &place) {
		const vector<const Government *> owners = Owners(*place.system);
		return ranges::find(owners, &government) == owners.end(); });
	Sort(systems);
	return systems;
}



string Map::Jumps(const System &system) const
{
	if(&system == player.GetSystem())
		return words("layer: you are here", {});
	if(!distance.HasRoute(system))
		return words("layer: no route", {});
	// Of what lies on the route the map counts the jumps along it.
	const vector<const System *> &plan = player.TravelPlan();
	const auto onRoute = ranges::find(plan, &system);
	const auto days = onRoute == plan.end() ? distance.Days(system) : plan.end() - onRoute;
	return days == 1 ? words("layer: one jump", {}) : words("layer: many jumps", {{"<number>", to_string(days)}});
}



vector<const Mission *> Map::Missions(const Place &place) const
{
	vector<const Mission *> missions;
	for(const Mission &mission : player.Missions() | views::filter(Job::IsOpen))
		if(!Job(mission, player, distance, words).Task(place).empty())
			missions.push_back(&mission);
	return missions;
}



string Map::Tasks(const Place &place) const
{
	const vector<const Mission *> missions = Missions(place);
	if(missions.size() == 1)
		return Job(*missions.front(), player, distance, words).Task(place);
	return missions.empty() ? string()
		: words("layer: missions there", {{"<number>", to_string(missions.size())}});
}



string Map::Jobs(const System &system) const
{
	vector<const Mission *> jobs;
	for(const Mission &job : player.AvailableJobs())
		if(job.Destination()->IsInSystem(&system))
			jobs.push_back(&job);
	const bool isFree = ranges::any_of(jobs, [this](const Mission *job) { return job->CanAccept(player); });
	if(jobs.size() == 1)
		return Job(*jobs.front(), player, distance, words).Name(true);
	return Wording::Together({words("layer: jobs there", {{"<number>", to_string(jobs.size())}}),
		isFree ? string() : words("layer: unavailable", {})});
}



vector<const Planet *> Map::Landings(const System &system, bool isWormhole) const
{
	vector<const Planet *> planets;
	if(!player.CanView(system))
		return planets;
	for(const StellarObject &object : system.Objects())
	{
		if(!object.HasSprite() || !object.HasValidPlanet())
			continue;
		const Planet *planet = object.GetPlanet();
		const bool isShut = planet->IsWormhole() && planet->GetWormhole()->WormholeDestination(system).Inaccessible();
		if(planet->IsWormhole() == isWormhole && !isShut && planet->IsAccessible(player.Flagship())
				&& ranges::find(planets, planet) == planets.end())
			planets.push_back(planet);
	}
	return planets;
}



bool Map::IsLinked(const System &from, const System &to) const
{
	return from.Links().contains(&to) && (player.CanView(from) || player.CanView(to));
}



vector<Place> Map::Exits(const System &from) const
{
	vector<Place> exits;
	const auto IsDrawn = [this](const System &to) { return Around::IsOnMap(to) && player.HasSeen(to); };
	for(const System *to : from.Links())
		if(IsDrawn(*to) && IsLinked(from, *to))
			exits.push_back({to});
	const Ship *flagship = player.Flagship();
	if(flagship && flagship->JumpNavigation().HasJumpDrive())
		for(const System *to : from.JumpNeighbors(flagship->JumpNavigation().JumpRange()))
			if(IsDrawn(*to))
				Add(exits, {to});
	ranges::sort(exits, {}, [&from](const Place &exit) { return Bearing(from, *exit.system); });
	for(const Planet *wormhole : Landings(from, true))
	{
		const System &to = wormhole->GetWormhole()->WormholeDestination(from);
		const bool isKnown = player.HasVisited(*wormhole) && wormhole->GetWormhole()->IsMappable() && player.CanView(to);
		exits.push_back({isKnown ? &to : &from, wormhole});
	}
	return exits;
}



string Map::Card(const Planet &planet, const System &system) const
{
	return Wording::Together({planet.DisplayName(), planet.IsInhabited() ? Around::OwnerOf(planet, system) : string(),
		words(planet.HasServices() ? STANDINGS.at(static_cast<size_t>(planet.GetFriendliness())) : "layer: no port", {}),
		planet.HasShipyard() ? words("layer: shipyard", {}) : string(),
		planet.HasOutfitter() ? words("layer: outfitter", {}) : string(),
		player.HasVisited(planet) ? string() : words("layer: not visited", {})});
}



string Map::Exit(const Place &place, const System &from) const
{
	const System &to = *place.system;
	if(!place.planet)
		return Wording::Together({NameOf(to), Direction(from, to, words),
			IsLinked(from, to) ? string() : words("layer: jump drive", {})});
	return Wording::Together({place.planet->DisplayName(), place.planet->Noun(),
		&to == &from ? string() : words("layer: leads to", {{"<system>", NameOf(to)}})});
}
