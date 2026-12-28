/* test_flight.cpp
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
#include "../../../../source/layer/Flight.h"

// ... and any system includes needed for the test file.
#include "../../../../source/AI.h"
#include "../../../../source/Command.h"
#include "../../../../source/Engine.h"
#include "../../../../source/GameData.h"
#include "../../../../source/Government.h"
#include "../../../../source/Minable.h"
#include "../../../../source/orders/OrderSet.h"
#include "../../../../source/Outfit.h"
#include "pilot.h"
#include "../../../../source/Planet.h"
#include "../../../../source/Point.h"
#include "screens.h"
#include "../../../../source/Ship.h"
#include "../../../../source/System.h"
#include "../../../../source/SystemEntry.h"

#include <memory>
#include <string>

namespace { // test namespace

// #region mock data
// A pilot in space, with the engine of the game; it only looks, so nothing there moves.
struct Space : Pilot {
	Space()
		: engine(player)
	{
		// What is chosen as the player arrives is no news.
		Frame();
	}

	// One frame: what is said then.
	std::string Frame()
	{
		engine.Step(true);
		Command show;
		std::string said;
		for(const std::string &text : flight.Step(engine, player, show, true, false, Words))
			said += text;
		return said;
	}

	std::string Pressed(const Command &command)
	{
		flight.Press(command);
		return Frame();
	}


	Engine engine;
	Flight flight;
};

// The same with three more ships in the fleet: one here, one in another system, and one in the bay of the first.
struct Fleet : Space {
	Fleet()
	{
		hive = Escort("Hive One", "Hive");
		wasp = Escort("Wasp One", "Wasp");
		wing = Escort("Wing");
		wing->SetSystem(GameData::Systems().Get("There"));
		engine.Place();
		// As in the game, where the engine still has it for a moment.
		hive->Carry(wasp);
		Frame();
		// Where the game puts them differs each time.
		player.Flagship()->Place(Point());
		hive->Place(Point(0., -300.));
		Frame();
	}

	// Go to this one in the list of the fleet, and say it.
	std::string At(const std::string &name)
	{
		flight.Open(true);
		std::string said = Pressed(Command::NEXT_THING);
		while(!said.empty() && !said.starts_with("Your ships"))
			said = Pressed(Command::NEXT_KIND);
		said.erase(0, said.find(". ") + 2);
		while(!said.empty() && !said.starts_with(name))
			said = Pressed(Command::NEXT_THING);
		return said;
	}

	// Go back to the first of this kind.
	void Turn(const std::string &kind)
	{
		flight.Open(true);
		std::string said = Pressed(Command::NEXT_THING);
		while(!said.empty() && !said.starts_with(kind))
			said = Pressed(Command::PREVIOUS_KIND);
	}

	// Enter on this one, with Shift or without.
	std::string Choose(const std::string &name, const Command &shift = Command())
	{
		At(name);
		// Who gets them is said a frame later.
		Pressed(Command::GO_THERE | shift);
		return Frame();
	}


	std::shared_ptr<Ship> hive;
	std::shared_ptr<Ship> wasp;
	std::shared_ptr<Ship> wing;
};
// #endregion mock data



// #region unit tests
TEST_CASE( "In flight the values begin with the first again after any other key", "[layer][flight]" ) {
	World();
	Space space;
	CHECK( space.Pressed(Command::NEXT_VALUE) == "shields 100%" );
	CHECK( space.Pressed(Command::NEXT_VALUE) == "hull 100%" );
	CHECK( space.Pressed(Command::PREVIOUS_VALUE) == "shields 100%" );
	space.flight.Begin();
	CHECK( space.Pressed(Command::NEXT_VALUE) == "shields 100%" );
	for(const Command &command : {Command::NEXT_THING, Command::WHERE})
	{
		space.Pressed(command);
		CHECK( space.Pressed(Command::NEXT_VALUE) == "shields 100%" );
	}
}

TEST_CASE( "On arrival the game pauses until the player goes on, but not in its own tests", "[layer][flight]" ) {
	World();
	for(const bool canPause : {true, false})
	{
		Space space;
		if(!canPause)
			space.flight.NeverPause();
		space.engine.Place();
		space.player.SetSystemEntry(SystemEntry::HYPERDRIVE);
		space.player.Flagship()->Place();
		// At once, for with a jump drive the next jump of a route begins in the same frame.
		space.Frame();
		CHECK( space.engine.IsPaused() == canPause );
	}
}

TEST_CASE( "Back from another screen the system is said, but not if the game has just done so", "[layer][flight]" ) {
	World();
	Space space;
	space.flight.Open(false);
	space.flight.Open(true);
	CHECK( space.Frame() == "Here, Republic" );
	CHECK( space.Frame().empty() );
	space.flight.Open(false);
	space.player.SetSystem(*GameData::Systems().Get("There"));
	CHECK( space.Frame().empty() );
	CHECK( space.Frame().empty() );
}

TEST_CASE( "What the game explains is said of the value that was said last", "[layer][flight]" ) {
	World();
	Space space;
	CHECK( space.Pressed(Command::EXPLAIN).empty() );
	space.Pressed(Command::NEXT_VALUE);
	CHECK( space.Pressed(Command::EXPLAIN) == "Total shield strength." );
}

TEST_CASE( "The comma says the target whenever no value comes before it", "[layer][flight]" ) {
	World();
	Space space;
	CHECK( space.Pressed(Command::PREVIOUS_VALUE) == "no target" );
	// One that is not around the ship, for it is in another system.
	const std::shared_ptr<Ship> target = space.Target();
	target->SetSystem(nullptr);
	space.Frame();
	const std::string text = space.Pressed(Command::PREVIOUS_VALUE);
	CHECK( text.starts_with("Quicksilver, Test") );
	CHECK( text.ends_with(", out of sight") );
	CHECK( space.Pressed(Command::NEXT_VALUE) == "shields 100%" );
	CHECK( space.Pressed(Command::PREVIOUS_VALUE) == text );
	CHECK( space.Pressed(Command::PREVIOUS_VALUE) == text );
}

TEST_CASE( "Who has died hears that once, and again at every key", "[layer][flight]" ) {
	World();
	Space space;
	const auto Dies = [&space] { return space.Frame().starts_with("You have died. "); };
	space.player.Flagship()->Destroy();
	CHECK( Dies() );
	CHECK( space.Frame().empty() );
	for(const Command &command : {Command::FIGHT, Command::PRIMARY})
	{
		space.flight.Passed(command);
		CHECK( Dies() );
	}
	CHECK( space.Pressed(Command::NEXT_VALUE).starts_with("You have died. ") );
	CHECK( space.Frame().empty() );
}

TEST_CASE( "Each time that the ship comes to a stop is said, once", "[layer][flight]" ) {
	World();
	Space space;
	Ship &flagship = *space.player.Flagship();
	space.engine.GetAI().IssueMoveTarget(Point(), space.player.GetSystem());
	for(int i = 0; i < 2; ++i)
	{
		flagship.SetCommands(Command::STOP);
		CHECK( space.Frame() == "Stopped." );
		CHECK( space.Frame().empty() );
		flagship.SetCommands(Command());
		CHECK( space.Frame().empty() );
	}
}

TEST_CASE( "What was wrong before the landing is not said to be over after it", "[layer][flight]" ) {
	World();
	Space space;
	space.player.Flagship()->Disable();
	CHECK( space.Frame().ends_with("Your ship is disabled.") );
	space.player.SetPlanet(GameData::Planets().Get("Home"));
	CHECK( space.Frame().empty() );
	space.player.Flagship()->Recharge();
	space.player.SetPlanet(nullptr);
	CHECK( space.Frame().empty() );
}

TEST_CASE( "That the asteroid breaks is said, and not that another becomes the target", "[layer][flight]" ) {
	World();
	Space space;
	Ship &flagship = *space.player.Flagship();
	auto asteroid = std::make_shared<Minable>();
	const auto other = std::make_shared<Minable>();
	flagship.SetTargetAsteroid(asteroid);
	CHECK( space.Frame().empty() );
	flagship.SetTargetAsteroid(other);
	CHECK( space.Frame().empty() );
	flagship.SetTargetAsteroid(asteroid);
	space.Frame();
	asteroid.reset();
	CHECK( space.Frame() == "The asteroid breaks." );
	CHECK( space.Frame().empty() );
}

TEST_CASE( "An asteroid that the ship is sent to is heard to break, also out of scanner range", "[layer][flight]" ) {
	World();
	Space space;
	auto asteroid = std::make_shared<Minable>();
	space.engine.GetAI().IssueAsteroidTarget(asteroid);
	CHECK( space.Frame().empty() );
	asteroid.reset();
	CHECK( space.Frame() == "The asteroid breaks." );
	CHECK( space.Frame().empty() );
}

TEST_CASE( "After a landing the asteroids are others, and did not break", "[layer][flight]" ) {
	World();
	Space space;
	auto asteroid = std::make_shared<Minable>();
	space.player.Flagship()->SetTargetAsteroid(asteroid);
	space.Frame();
	space.player.SetPlanet(GameData::Planets().Get("Home"));
	space.Frame();
	asteroid.reset();
	space.player.SetPlanet(nullptr);
	CHECK( space.Frame().empty() );
}

TEST_CASE( "The ships of the fleet are told wherever they are", "[layer][flight][fleet]" ) {
	World();
	Fleet fleet;
	fleet.At("Hive One");
	fleet.flight.Open(true);
	CHECK( fleet.Pressed(Command::NEXT_THING).starts_with("Your ships, 3. ") );
	CHECK( fleet.At("Hive One") == "Hive One, Hive, 300 north" );
	CHECK( fleet.At("Wasp One") == "Wasp One, Wasp, aboard Hive One, 300 north" );
	CHECK( fleet.At("Wing") == "Wing, Test, in unexplored system, north" );
	fleet.player.Visit(*GameData::Systems().Get("There"));
	CHECK( fleet.At("Wing") == "Wing, Test, in There, north" );
	// The way to this one she does not know.
	fleet.wing->SetSystem(GameData::Systems().Get("Far"));
	CHECK( fleet.At("Wing") == "Wing, Test, in unexplored system" );
}

TEST_CASE( "Of a ship of the fleet is told what is not full, and what it cannot do", "[layer][flight][fleet]" ) {
	World();
	Fleet fleet;
	fleet.hive->TransferFuel(150., nullptr);
	CHECK( fleet.At("Hive One") == "Hive One, Hive, fuel 50%, 300 north" );
	fleet.hive->TransferFuel(75., nullptr);
	CHECK( fleet.At("Hive One") == "Hive One, Hive, cannot jump, fuel 25%, 300 north" );
	// One that is carried goes along with its carrier.
	CHECK( fleet.At("Wasp One") == "Wasp One, Wasp, aboard Hive One, 300 north" );
	fleet.hive->Disable();
	CHECK( fleet.At("Hive One").starts_with("Hive One, Hive, disabled, hull ") );
}

TEST_CASE( "A ship of the fleet tells what it does on orders, and its formation", "[layer][flight][fleet]" ) {
	World();
	Fleet fleet;
	AI &ai = fleet.engine.GetAI();
	fleet.Choose("Hive One");
	ai.UpdateKeys(fleet.player, Command::HOLD_POSITION);
	ai.UpdateKeys(fleet.player, Command::HOLD_FIRE);
	CHECK( fleet.At("Hive One") == "Hive One, Hive, holding position, holding fire, chosen, 300 north" );
	ai.IssueFormationChange(fleet.player);
	const std::string orders = "gathering around you, holding fire, Vic formation";
	CHECK( fleet.At("Hive One") == "Hive One, Hive, " + orders + ", chosen, 300 north" );
	CHECK( fleet.At("Wing").find("holding") == std::string::npos );
}

TEST_CASE( "Every order that a ship of the fleet can have is told", "[layer][flight][fleet]" ) {
	World();
	Fleet fleet;
	AI &ai = fleet.engine.GetAI();
	const std::shared_ptr<Ship> target = fleet.Target();
	const auto asteroid = std::make_shared<Minable>();
	const auto Doing = [&fleet](const std::string &order) {
		CHECK( fleet.At("Hive One") == "Hive One, Hive, " + order + ", chosen, 300 north" );
	};
	fleet.Choose("Hive One");
	ai.IssueShipTarget(target);
	Doing("following another ship");
	target->SetGovernment(GameData::Governments().Get("Pirate"));
	ai.IssueShipTarget(target);
	Doing("attacking");
	ai.IssueMoveTarget(Point(), fleet.player.GetSystem());
	Doing("flying where you sent it");
	ai.IssueAsteroidTarget(asteroid);
	Doing("mining");
	ai.IssueHarvest();
	Doing("picking up");
	// One in a bay cannot follow them yet.
	fleet.player.ClearSelectedEscorts();
	ai.IssueHarvest();
	CHECK( fleet.At("Wasp One").find("picking") == std::string::npos );
}

TEST_CASE( "That a ship with the same name gets the orders is said as well", "[layer][flight][fleet]" ) {
	World();
	Fleet fleet;
	fleet.Choose("Hive One");
	fleet.wing->SetGivenName("Hive One");
	fleet.player.SelectEscort(fleet.wing.get(), false);
	CHECK( fleet.Frame().find("Orders to Hive One.") != std::string::npos );
}

TEST_CASE( "Enter gives the orders to one ship of the fleet, and once more to all", "[layer][flight][fleet]" ) {
	World();
	Fleet fleet;
	CHECK( fleet.Choose("Hive One") == "Orders to Hive One." );
	CHECK( fleet.Choose("Wing") == "Orders to Wing." );
	CHECK( fleet.Choose("Wasp One") == "Orders to Wasp One." );
	CHECK( fleet.Choose("Wasp One") == "Orders to the whole fleet." );
	CHECK( fleet.Choose("Hive One", Command::SHIFT) == "Orders to Hive One." );
	CHECK( fleet.Choose("Wing", Command::SHIFT) == "Orders to Hive One, Wing." );
	// Which of them there are the semicolon tells as well.
	CHECK( fleet.Pressed(Command::WHERE).find(". Orders to Hive One, Wing.") != std::string::npos );
	CHECK( fleet.Choose("Hive One", Command::SHIFT) == "Orders to Wing." );
	CHECK( fleet.Choose("Hive One", Command::SHIFT) == "Orders to Wing, Hive One." );
	CHECK( fleet.Choose("Hive One") == "Orders to Hive One." );
	CHECK( fleet.Choose("Hive One", Command::SHIFT) == "Orders to the whole fleet." );
	CHECK( fleet.Pressed(Command::WHERE).find("Orders") == std::string::npos );
}

TEST_CASE( "Who gets the orders is chosen without another target", "[layer][flight][fleet]" ) {
	World();
	Fleet fleet;
	const std::shared_ptr<Ship> target = fleet.Target();
	fleet.Frame();
	fleet.Choose("Hive One");
	CHECK( fleet.player.Flagship()->GetTargetShip() == target );
	// But the keys of the game can make it both.
	fleet.player.Flagship()->SetTargetShip(fleet.hive);
	fleet.Frame();
	CHECK( fleet.At("Hive One") == "Hive One, Hive, target, chosen, 300 north" );
}

TEST_CASE( "Shift with Enter sends those that get the orders, but not to the unknown", "[layer][flight][fleet]" ) {
	World();
	Fleet fleet;
	fleet.Choose("Hive One");
	const auto Send = [&fleet] {
		fleet.Turn("Exits");
		fleet.Pressed(Command::GO_THERE | Command::SHIFT);
		return fleet.engine.GetAI().OrdersOf(*fleet.hive);
	};
	CHECK( !Send() );
	CHECK( fleet.Frame() == "Nothing changes here." );
	const System *there = GameData::Systems().Get("There");
	fleet.player.Visit(*there);
	const OrderSet *orders = Send();
	REQUIRE( orders );
	CHECK( orders->GetTargetSystem() == there );
	CHECK( !fleet.player.HasTravelPlan() );
	CHECK( !fleet.engine.GetAI().OrdersOf(*fleet.player.Flagship()) );
}

TEST_CASE( "An order to all leaves nobody out who has it already, and once all have it takes it back", "[fleet]" ) {
	World();
	Fleet fleet;
	const auto enemy = std::make_shared<Ship>(*GameData::Ships().Get("Raider"));
	enemy->SetGovernment(GameData::Governments().Get("Pirate"));
	enemy->SetSystem(fleet.player.GetSystem());
	AI &ai = fleet.engine.GetAI();
	const auto Has = [&ai, &enemy](const std::shared_ptr<Ship> &ship) {
		const OrderSet *orders = ai.OrdersOf(*ship);
		return orders && orders->GetTargetShip() == enemy;
	};
	fleet.player.SelectEscort(fleet.player.Flagship(), false);
	ai.IssueShipTarget(enemy);
	CHECK( Has(fleet.player.FlagshipPtr()) );
	fleet.player.ClearSelectedEscorts();
	ai.IssueShipTarget(enemy);
	CHECK( Has(fleet.player.FlagshipPtr()) );
	CHECK( Has(fleet.hive) );
	// By that the ship of the player knows whom to attack.
	CHECK( fleet.player.Flagship()->GetTargetShip() == enemy );
	ai.IssueShipTarget(enemy);
	CHECK_FALSE( Has(fleet.player.FlagshipPtr()) );
	CHECK_FALSE( Has(fleet.hive) );
}

TEST_CASE( "A ship of the fleet that lies here disabled is boarded", "[layer][flight][fleet]" ) {
	World();
	Fleet fleet;
	fleet.hive->Disable();
	fleet.Choose("Hive One");
	CHECK( fleet.player.SelectedEscorts().empty() );
	CHECK( fleet.player.Flagship()->GetTargetShip() == fleet.hive );
	CHECK( fleet.Choose("Hive One", Command::SHIFT) == "Orders to Hive One." );
}

TEST_CASE( "A secondary weapon is said when a key chooses it, and when its ammunition is gone", "[layer][flight]" ) {
	World();
	Space space;
	const auto Choose = [&space] {
		space.flight.Passed(Command::SELECT);
		space.player.SelectNextSecondary();
		return space.Frame();
	};
	CHECK( Choose() == "Launcher, 3" );
	const Outfit *missile = GameData::Outfits().Get("Missile");
	space.player.Flagship()->AddOutfit(missile, -1);
	CHECK( space.Frame().empty() );
	space.player.Flagship()->AddOutfit(missile, -2);
	CHECK( space.Frame() == "Launcher, 0" );
	CHECK( space.Frame().empty() );
	CHECK( Choose() == "No secondary weapon chosen." );
}

TEST_CASE( "The secondary weapon that was said last is chosen beside the others", "[layer][flight]" ) {
	World();
	Space space;
	const auto Toggle = [&space] {
		space.Pressed(Command::SELECT | Command::SHIFT);
		return space.Frame();
	};
	// Nothing was said yet.
	CHECK( Toggle() == "Nothing changes here." );
	while(!space.Pressed(Command::NEXT_VALUE).starts_with("Launcher"))
		continue;
	CHECK( Toggle() == "Launcher, 3" );
	// The place in the values stays.
	CHECK( Toggle() == "No secondary weapon chosen." );
	CHECK( space.player.SelectedSecondaryWeapons().empty() );
	// The same key reaches the game as well, when it asks the keyboard, and then it is not to choose the next one.
	space.engine.GetAI().UpdateKeys(space.player, Command::SELECT | Command::SHIFT);
	CHECK( space.player.SelectedSecondaryWeapons().empty() );
	space.engine.GetAI().UpdateKeys(space.player, Command::SELECT);
	CHECK( space.player.SelectedSecondaryWeapons().size() == 1 );
}
// #endregion unit tests



} // test namespace
