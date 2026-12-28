/* Job.cpp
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

#include "Job.h"

#include "../Color.h"
#include "../DistanceMap.h"
#include "../text/Format.h"
#include "../Mission.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../Preferences.h"

#include <algorithm>
#include <cstdint>

using namespace std;

using Place = Trail::Place;

namespace {
	bool IsAt(const Place &place, const Planet *planet)
	{
		return place.planet ? planet == place.planet : planet->IsInSystem(place.system);
	}
}



Job::Job(const Mission &mission, const PlayerInfo &player, const DistanceMap &distance, const Wording::Words &words)
	: mission(mission), player(player), distance(distance), words(words)
{
}



bool Job::IsOpen(const Mission &mission)
{
	return mission.IsVisible() && !mission.IsFailed();
}



vector<Place> Job::Stops(const Mission &mission)
{
	vector<Place> stops;
	for(const Planet *stopover : mission.Stopovers())
		stops.push_back({stopover->GetSystem(), stopover, &mission});
	for(const auto *systems : {&mission.Waypoints(), &mission.MarkedSystems(), &mission.TrackedSystems()})
		for(const System *system : *systems)
			if(ranges::find(stops, system, &Place::system) == stops.end())
				stops.push_back({system, nullptr, &mission});
	return stops;
}



bool Job::IsOnRoute(const Mission &mission, const PlayerInfo &player)
{
	// The plan begins with where it ends.
	const vector<const System *> &plan = player.TravelPlan();
	const auto end = ranges::find(plan, mission.Destination()->GetSystem());
	return end != plan.end() && ranges::all_of(Stops(mission), [&player, &plan, &end](const Place &stop) {
		return stop.system == player.GetSystem() || ranges::find(end, plan.end(), stop.system) != plan.end(); });
}



string Job::Name(bool isOffered) const
{
	string state;
	if(isOffered && !mission.HasSpace(player))
		state = words("layer: no space", {});
	else if(isOffered && !mission.CanAccept(player))
		state = words("layer: unavailable", {});
	else if(mission.IsFailed())
		state = words("layer: failed", {});
	else if(!isOffered && !mission.IsSatisfied(player))
		state = words("layer: unfinished", {});
	// The game draws some kinds of missions in a colour of their own.
	const Color *color = mission.Unselected();
	return Wording::Together({mission.DisplayName(), color ? words("color: " + color->TrueName(), {}) : string(), state});
}



string Job::Payment() const
{
	const int64_t payment = mission.DisplayedPayment();
	return payment ? Format::CreditString(payment, false) : string();
}



string Job::Load() const
{
	return Wording::Together({mission.CargoSize() ? Format::CargoString(mission.CargoSize(), mission.Cargo()) : string(),
		mission.Passengers() ? words("layer: takes passengers", {{"<number>", to_string(mission.Passengers())}})
			: string()});
}



string Job::Along() const
{
	const System *system = mission.Destination()->GetSystem();
	vector<string> same;
	vector<string> onTheWay;
	for(const Mission &other : player.Missions())
	{
		if(&other == &mission || !IsOpen(other))
			continue;
		vector<Place> places = Stops(other);
		places.push_back({other.Destination()->GetSystem()});
		const auto Passes = [this, system](const Place &place) {
			const vector<const System *> way = distance.HasRoute(*place.system) ? distance.Plan(*place.system)
				: vector<const System *>();
			return ranges::find(way, system) != way.end(); };
		if(ranges::find(places, system, &Place::system) != places.end())
			same.push_back(other.DisplayName());
		else if(ranges::any_of(places, Passes))
			onTheWay.push_back(other.DisplayName());
	}
	return Wording::Together({IsOnRoute(mission, player) ? words("layer: on your route", {}) : string(),
		same.empty() ? string() : words("layer: same system", {{"<missions>", Wording::Together(same)}}),
		onTheWay.empty() ? string() : words("layer: on the way", {{"<missions>", Wording::Together(onTheWay)}})});
}



string Job::Task(const Place &place) const
{
	const string &name = mission.DisplayName();
	const string &destination = mission.Destination()->DisplayName();
	// Most of them name it: "Delivery to New Tibet".
	if(IsAt(place, mission.Destination()))
		return Wording::Together({name, name.find(destination) == string::npos ? destination : string(),
			mission.IsSatisfied(player) ? string() : words("layer: unfinished", {}), Deadline()});
	const string stop = Stop(place);
	return stop.empty() ? stop : Wording::Together({name, stop});
}



string Job::Stop(const Place &place) const
{
	const auto stop = ranges::find_if(mission.Stopovers(), [&place](const Planet *planet) { return IsAt(place, planet); });
	if(stop != mission.Stopovers().end())
		return words("layer: stop", {{"<planet>", (*stop)->DisplayName()}});
	if(place.planet)
		return {};
	if(mission.Waypoints().contains(place.system))
		return words("layer: fly through", {});
	if(mission.MarkedSystems().contains(place.system) || mission.TrackedSystems().contains(place.system))
		return words("layer: marked", {});
	return {};
}



string Job::Deadline() const
{
	if(!mission.Deadline() || mission.IsFailed())
		return {};
	string days = words("layer: days left", {{"<number>", to_string(mission.Deadline() - player.GetDate())}});
	if(!Preferences::Has(Preferences::MAP_DEADLINE_BLINK_BY_DISTANCE)
			|| !distance.HasRoute(*mission.Destination()->GetSystem()))
		return days;
	// The game counts today as well, and not that a take-off takes a day.
	const int spare = player.RemainingDeadline(mission) - (player.GetPlanet() ? 2 : 1);
	return Wording::Together({days, spare < 0 ? words("layer: too late", {})
		: words("layer: to spare", {{"<number>", to_string(spare)}})});
}
