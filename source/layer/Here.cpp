/* Here.cpp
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

#include "Here.h"

#include "../AI.h"
#include "Around.h"
#include "../Command.h"
#include "../Engine.h"
#include "../Government.h"
#include "Job.h"
#include "Lookout.h"
#include "../Mission.h"
#include "../orders/OrderSet.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "Route.h"
#include "../Ship.h"
#include "../ShipEvent.h"
#include "../ShipJumpNavigation.h"
#include "../StellarObject.h"
#include "../System.h"
#include "../SystemEntry.h"
#include "Thing.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <memory>
#include <ranges>
#include <set>

using namespace std;

namespace {
	// The ships here that a mission is about, and how many enemies there are, with where the nearest is.
	vector<string> Ships(const Engine &engine, const PlayerInfo &player, const Wording::Words &words)
	{
		vector<string> texts;
		if(const vector<string> names = Around::Wanted(engine, player); !names.empty())
			texts.push_back(words("layer: mission ships", {{"<names>", Wording::Together(names)}}));
		vector<Thing> things = Around::Look(engine, player, words);
		erase_if(things, [](const Thing &thing) { return thing.kind != Thing::Kind::ENEMY; });
		if(things.empty())
			return texts;
		Thing nearest = *ranges::min_element(things, {}, [](const Thing &thing) { return hypot(thing.x, thing.y); });
		nearest.text = Wording::Together({words("layer: enemies", {}), to_string(things.size())});
		texts.push_back(Lookout::Text(nearest, words));
		return texts;
	}

	// Where the ship can take fuel here, if it has too little to go on.
	string Fuel(const PlayerInfo &player, const Wording::Words &words)
	{
		const Ship &flagship = *player.Flagship();
		if(flagship.FuelLevel() >= flagship.JumpNavigation().JumpFuel() && Route::IsWithinReach(player))
			return {};
		const vector<string> names = Route::Fuel(*player.GetSystem(), player);
		return names.empty() ? string() : words("layer: fuel here", {{"<planets>", Wording::Together(names)}});
	}

	bool IsSent(const Engine &engine, const PlayerInfo &player)
	{
		const OrderSet *orders = engine.GetAI().OrdersOf(*player.Flagship());
		return orders && orders->GetTargetSystem() && orders->GetTargetSystem() != player.GetSystem();
	}

	// What the ship does by itself.
	string Way(Engine &engine, const PlayerInfo &player, const Wording::Words &words)
	{
		const Command &autopilot = engine.GetAI().Autopilot();
		const Ship &flagship = *player.Flagship();
		const StellarObject *object = flagship.GetTargetStellar();
		if(autopilot.Has(Command::LAND) && object && object->GetPlanet()->CanLand(flagship))
			return words("layer: lands", {{"<name>", object->DisplayName()}});
		const System *next = player.HasTravelPlan() ? player.TravelPlan().back() : flagship.GetTargetSystem();
		// In the frame of the arrival the autopilot does not know yet that it is there.
		if(autopilot.Has(Command::JUMP | Command::FLEET_JUMP) && next)
			return words("layer: jumps to", {{"<system>", Around::NameOf(*next, player, words)}});
		return {};
	}
}



string Here::Name(const Engine &engine, const PlayerInfo &player, const Wording::Words &words)
{
	const System &system = *player.GetSystem();
	return Wording::Sentences({words("layer: in space", {{"<system>", system.DisplayName()},
		{"<government>", system.GetGovernment()->DisplayName()}}),
		engine.IsPaused() ? words("layer: paused", {}) : string()});
}



string Here::Missions(const PlayerInfo &player, const Wording::Words &words)
{
	vector<string> names;
	for(const Mission &mission : player.Missions() | views::filter(Job::IsOpen))
	{
		set<const Planet *> planets = mission.Stopovers();
		if(mission.IsSatisfied(player, true))
			planets.insert(mission.Destination());
		for(const Planet *planet : planets)
			if(planet->IsInSystem(player.GetSystem()) && planet->IsAccessible(player.Flagship())
					&& ranges::find(names, planet->DisplayName()) == names.end())
				names.push_back(planet->DisplayName());
	}
	return names.empty() ? string() : words("layer: mission", {{"<planets>", Wording::Together(names)}});
}



string Here::Tell(Engine &engine, const PlayerInfo &player, const Wording::Words &words)
{
	vector<string> texts = {Name(engine, player, words), Missions(player, words)};
	ranges::copy(Ships(engine, player, words), back_inserter(texts));
	texts.push_back(Route::Tell(player, words));
	texts.push_back(Fuel(player, words));
	if(const string names = Around::Commanded(player); !names.empty())
		texts.push_back(words("layer: orders to", {{"<names>", names}}));
	texts.push_back(Way(engine, player, words));
	return Wording::Sentences(texts);
}



optional<vector<string>> Here::Arrival(Engine &engine, const PlayerInfo &player, const Wording::Words &words)
{
	// The game has the same event for it when the ship has taken off.
	const auto IsArrival = [&player](const ShipEvent &event) {
		return (event.Type() & ShipEvent::JUMP) && event.Actor().get() == player.Flagship();
	};
	if(ranges::none_of(engine.Events(), IsArrival))
		return nullopt;

	vector<string> reasons = Ships(engine, player, words);
	const Command &autopilot = engine.GetAI().Autopilot();
	// From a planet nothing passes by unheard, and a ship that lands by itself is where the player sent it.
	if(player.GetSystemEntry() != SystemEntry::TAKE_OFF && !autopilot.Has(Command::LAND))
	{
		if(const string missions = Missions(player, words); !missions.empty())
			reasons.insert(reasons.begin(), missions);
		// Without a route or the fuel for it the ship comes to a stop here, and the game says so; unless it was sent to
		// another system from the map.
		else if(!autopilot.Has(Command::JUMP | Command::FLEET_JUMP) && !IsSent(engine, player))
			return reasons;
	}
	return reasons.empty() ? nullopt : optional(reasons);
}
