/* test_route.cpp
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

#include "es-test.hpp"

// Include only the tested class's header.
#include "../../../../source/layer/Route.h"

// ... and any system includes needed for the test file.
#include "../../../../source/GameData.h"
#include "pilot.h"
#include "../../../../source/PlayerInfo.h"
#include "saved.h"
#include "screens.h"
#include "../../../../source/Ship.h"
#include "../../../../source/System.h"

#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
// A saved game with a route of three jumps, there and back and there again.
struct Planned : Loaded {
	explicit Planned(const std::string &more = {}) : Loaded(more)
	{
		const System *here = player.GetSystem();
		const System *there = GameData::Systems().Get("There");
		player.Visit(*there);
		player.TravelPlan() = {there, here, there};
	}

	std::string Told()
	{
		return Route::Tell(player, Words);
	}

	std::string Leg(std::size_t number)
	{
		return Route::Leg(number, player, Words);
	}
};
// #endregion mock data



// #region unit tests
TEST_CASE( "The route says where it goes, how far the fuel does, and the first mission on it", "[layer][route]" ) {
	World();
	CHECK( Route::Tell(Loaded().player, Words).empty() );
	const std::string route = "Route to There, jumps: 3, fuel for 3, next: There";
	CHECK( Planned().Told() == route );
	CHECK( Planned(Mission()).Told() == route + ". Mission on the way: Here, jumps: 2" );
	// No ship goes along it.
	Planned parked;
	parked.player.ParkShip(parked.player.Ships().front().get(), true);
	CHECK( parked.Told().empty() );
	// Where it ends is said already.
	CHECK( Planned(Mission("\twaypoint There\n")).Told().find("on the way: There, jumps: 1") != std::string::npos );
}

TEST_CASE( "Each jump of it tells how far the fuel goes, and where there is more", "[layer][route]" ) {
	World();
	Planned planned;
	CHECK( planned.Leg(1).empty() );
	planned.player.Flagship()->TransferFuel(150., nullptr);
	CHECK( planned.Leg(0).empty() );
	CHECK( planned.Leg(1) == "fuel, out of reach of your fuel" );
	CHECK( planned.Leg(2) == "out of reach of your fuel" );
}

TEST_CASE( "Each jump of it tells who of the fleet cannot come along", "[layer][route]" ) {
	World();
	Planned planned;
	// It has no drive.
	planned.player.BuyShip(GameData::Ships().Get("Raider"), "Wing");
	CHECK( planned.Leg(0) == "within reach of your own ship only" );
	planned.player.Ships().back()->SetIsParked(true);
	CHECK( planned.Leg(0).empty() );
}
// #endregion unit tests



} // test namespace
