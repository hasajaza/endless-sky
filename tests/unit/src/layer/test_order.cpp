/* test_order.cpp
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
#include "../../../../source/layer/Order.h"

// ... and any system includes needed for the test file.
#include "../../../../source/AI.h"
#include "../../../../source/layer/Around.h"
#include "../../../../source/Command.h"
#include "../../../../source/Engine.h"
#include "../../../../source/GameData.h"
#include "../../../../source/orders/OrderSet.h"
#include "pilot.h"
#include "../../../../source/PlayerInfo.h"
#include "saved.h"
#include "screens.h"
#include "../../../../source/Ship.h"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
// A ship of a mission that flies along, but is in another system: Enter on it.
struct Elsewhere : Loaded {
	Elsewhere()
		: Loaded(Mission(Somebody("accompany", "There", "Merchant", "escort"))),
		target(std::make_shared<Ship>(*GameData::Ships().Get("Raider")))
	{
		Place();
		player.Flagship()->SetTargetShip(target);
	}

	void Disable()
	{
		for(const std::shared_ptr<Ship> &ship : engine.Ships())
			if(ship.get() != player.Flagship())
				ship->Disable();
	}

	// Whether anything came of it.
	bool IsAnswered()
	{
		const std::vector<Thing> things = Around::Look(engine, player, Words);
		const auto thing = std::ranges::find(things, Thing::Kind::OWN, &Thing::kind);
		REQUIRE( thing != things.end() );
		Command show;
		const std::string text = Order::Give(*thing, false, engine, player, show, Words);
		return !text.empty() || show || player.Flagship()->GetTargetShip() != target;
	}


	std::shared_ptr<Ship> target;
};
// #endregion mock data



// #region unit tests
TEST_CASE( "Of who flies along but is in another system nothing is asked", "[layer][order]" ) {
	World();
	Elsewhere elsewhere;
	CHECK_FALSE( elsewhere.IsAnswered() );
	elsewhere.Disable();
	CHECK_FALSE( elsewhere.IsAnswered() );
}

TEST_CASE( "What the ship cannot do for want of something is said", "[layer][order]" ) {
	World();
	Loaded pilot(Mission(Somebody("kill", "Here")));
	pilot.Place();
	const auto Enter = [&pilot](Thing::Kind kind) {
		const std::vector<Thing> things = Around::Look(pilot.engine, pilot.player, Words);
		const auto thing = std::ranges::find(things, kind, &Thing::kind);
		REQUIRE( thing != things.end() );
		Command show;
		return Order::Give(*thing, false, pilot.engine, pilot.player, show, Words);
	};
	CHECK( Enter(Thing::Kind::ENEMY).empty() );
	Preferences::Set(Preferences::CONTROL_FLAGSHIP_WITH_ORDERS, false);
	CHECK( Enter(Thing::Kind::ENEMY).starts_with("For this \"Control ship with orders\" has to be on, ") );
	// To land and to jump needs no order.
	CHECK( Enter(Thing::Kind::PLANET).empty() );
}

TEST_CASE( "Enter on an exit is a route of one jump, in place of another route", "[layer][order]" ) {
	World();
	Loaded pilot;
	pilot.Place();
	PlayerInfo &player = pilot.player;
	const System &there = *GameData::Systems().Get("There");
	const System &busy = *GameData::Systems().Get("Busy");
	const auto Enter = [&pilot](const System &system) {
		Command show;
		const Thing exit{&system, Thing::Kind::EXIT, system.DisplayName(), 0., 100., 0., false};
		return Order::Give(exit, false, pilot.engine, pilot.player, show, Words);
	};
	CHECK( Enter(there).empty() );
	CHECK( player.TravelPlan() == std::vector<const System *>{&there} );
	// The way that she had planned stays as it is.
	player.TravelPlan() = {&busy, &there};
	CHECK( Enter(there).empty() );
	CHECK( player.TravelPlan().size() == 2 );
	Ship &flagship = *player.Flagship();
	flagship.TransferFuel(flagship.Attributes().Get("fuel capacity"), nullptr);
	CHECK( Enter(busy) == "Your ship has not the fuel or the drive for that jump." );
	CHECK( player.TravelPlan().size() == 2 );
}

TEST_CASE( "Enter on a friend hails it, and leaves the order to attack as it is", "[layer][order]" ) {
	World();
	Loaded pilot(Mission(Somebody("accompany", "Here", "Merchant", "escort")));
	pilot.Place();
	const Ship &flagship = *pilot.player.Flagship();
	const auto enemy = std::make_shared<Ship>(*GameData::Ships().Get("Raider"));
	enemy->SetGovernment(GameData::Governments().Get("Pirate"));
	enemy->SetSystem(flagship.GetSystem());
	const AI &ai = pilot.engine.GetAI();
	pilot.engine.GetAI().IssueShipTarget(enemy);
	REQUIRE( ai.OrdersOf(flagship) );

	const std::vector<Thing> things = Around::Look(pilot.engine, pilot.player, Words);
	const auto thing = std::ranges::find(things, Thing::Kind::OWN, &Thing::kind);
	REQUIRE( thing != things.end() );
	Command show;
	Order::Give(*thing, false, pilot.engine, pilot.player, show, Words);
	CHECK( show.Has(Command::HAIL) );
	const Body *target = flagship.GetTargetShip().get();
	CHECK( target == thing->id );
	REQUIRE( ai.OrdersOf(flagship) );
	CHECK( ai.OrdersOf(flagship)->GetTargetShip() == enemy );
}
// #endregion unit tests



} // test namespace
