/* Route.cpp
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

#include "Route.h"

#include "Around.h"
#include "Map.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../RoutePlan.h"
#include "../Ship.h"
#include "../ShipJumpNavigation.h"
#include "../StellarObject.h"
#include "../System.h"

#include <algorithm>
#include <iterator>
#include <memory>
#include <ranges>

using namespace std;



string Route::Tell(const PlayerInfo &player, const Wording::Words &words)
{
	if(!player.HasTravelPlan() || !player.Flagship())
		return {};
	const vector<const System *> &plan = player.TravelPlan();
	const Planet *planet = player.TravelDestination();
	const string end = Wording::Together({planet && planet->IsInSystem(plan.front()) ? planet->DisplayName() : string(),
		Around::NameOf(*plan.front(), player, words)});
	string route = words("layer: route", {{"<end>", end}, {"<number>", to_string(plan.size())},
		{"<reach>", to_string(Reach(*player.Flagship(), player))}});
	if(plan.size() == 1)
		return route;
	const string next = words("layer: next", {{"<system>", Around::NameOf(*plan.back(), player, words)}});
	const auto passed = ranges::find_if(plan.rbegin(), prev(plan.rend()),
		[&player](const System *system) { return Map::IsAsking(*system, player); });
	return Wording::Sentences({Wording::Together({route, next}), passed == prev(plan.rend()) ? string()
		: words("layer: mission on the way", {{"<system>", Around::NameOf(**passed, player, words)},
			{"<number>", to_string(passed - plan.rbegin() + 1)}})});
}



string Route::Leg(size_t number, const PlayerInfo &player, const Wording::Words &words)
{
	const Ship &flagship = *player.Flagship();
	const System &system = *player.TravelPlan().rbegin()[static_cast<ptrdiff_t>(number)];
	const string fuel = IsWithinReach(player) || Fuel(system, player).empty() ? string()
		: words("layer: fuel there", {});
	if(number >= Reach(flagship, player))
		return Wording::Together({fuel, words("layer: beyond reach", {})});
	const bool isLeft = ranges::any_of(player.Ships(), [number, &player, &flagship](const shared_ptr<Ship> &ship) {
		return !ship->IsParked() && !ship->CanBeCarried() && ship->GetSystem() == flagship.GetSystem()
			&& (ship->IsDisabled() || number >= Reach(*ship, player)); });
	return Wording::Together({fuel, isLeft ? words("layer: own reach", {}) : string()});
}



bool Route::IsWithinReach(const PlayerInfo &player)
{
	return Reach(*player.Flagship(), player) == player.TravelPlan().size();
}



vector<string> Route::Fuel(const System &system, const PlayerInfo &player)
{
	vector<string> names;
	for(const StellarObject &object : system.Objects())
		if(player.CanView(system) && object.HasValidPlanet() && object.GetPlanet()->HasFuelFor(*player.Flagship()))
			names.push_back(object.DisplayName());
	return names;
}



size_t Route::Reach(const Ship &ship, const PlayerInfo &player)
{
	// What a jump has taken already counts, as on the map.
	double fuel = ship.FuelLevel() + ship.FuelUsedForHyperspacing();
	const System *from = player.GetSystem();
	size_t count = 0;
	for(const System *to : player.TravelPlan() | views::reverse)
	{
		// A wormhole takes none, of no ship.
		const bool isJump = RoutePlan(*from, *to, &player).RequiredFuel();
		const double cost = isJump ? ship.JumpNavigation().GetCheapestJump(from, to).fuelCost : 0.;
		fuel -= cost;
		if(fuel < 0. || (isJump && cost == 0.))
			break;
		from = to;
		++count;
	}
	return count;
}
