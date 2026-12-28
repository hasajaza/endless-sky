/* test_signs.cpp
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
#include "../../../../source/layer/Signs.h"

// ... and any system includes needed for the test file.
#include "../../../../source/AI.h"
#include "../../../../source/Angle.h"
#include "../../../../source/Command.h"
#include "../../../../source/DamageDealt.h"
#include "../../../../source/Engine.h"
#include "../../../../source/Flotsam.h"
#include "../../../../source/GameData.h"
#include "../../../../source/Outfit.h"
#include "pilot.h"
#include "../../../../source/Planet.h"
#include "../../../../source/Point.h"
#include "screens.h"
#include "../../../../source/Ship.h"
#include "../../../../source/ShipEvent.h"
#include "../../../../source/Visual.h"

#include <algorithm>
#include <list>
#include <memory>
#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
using Texts = std::vector<std::string>;

struct Sky : Pilot {
	explicit Sky(const std::string &model = "Test")
		: Pilot(model), engine(player)
	{
	}

	// All that is to be seen now.
	Texts Seen()
	{
		Texts texts;
		for(const Alarm::Sign &sign : Signs::Look(engine, player, Words))
			texts.push_back(sign.text);
		return texts;
	}

	// Somebody of the government of the player did this to that ship.
	void Happens(const std::shared_ptr<Ship> &ship, int type)
	{
		engine.Events().emplace_back(GameData::PlayerGovernment(), ship, type);
	}


	Engine engine;
};
// #endregion mock data



// #region unit tests
TEST_CASE( "Nothing is told of a ship that nothing happens to", "[layer][signs]" ) {
	World();
	CHECK( Sky().Seen().empty() );
}

TEST_CASE( "A hit says what is left of the shields, and without shields of the hull", "[layer][signs]" ) {
	World();
	const DamageDealt damage(*GameData::Outfits().Get("Launcher")->GetWeapon(), 1.);
	Sky sky;
	sky.player.Flagship()->TakeDamage(damage, nullptr);
	CHECK( sky.Seen() == Texts{"Hit, shields 100%."} );
	Sky bare("Twin");
	bare.player.Flagship()->TakeDamage(damage, nullptr);
	CHECK( bare.Seen() == Texts{"Hit, hull 100%."} );
}

TEST_CASE( "A ship that is disabled says so, and each percentage that it fell below is a sign", "[layer][signs]" ) {
	World();
	Sky sky;
	sky.player.Flagship()->Disable();
	const Texts texts = sky.Seen();
	CHECK( std::ranges::count(texts, "shields 0%") == 4 );
	CHECK( std::ranges::count(texts, "hull 18%") == 2 );
	CHECK( std::ranges::count(texts, "Your ship is disabled.") == 1 );
}

TEST_CASE( "A ship that was sent somewhere has stopped once it lies still there", "[layer][signs]" ) {
	World();
	Sky sky;
	Ship &flagship = *sky.player.Flagship();
	sky.engine.GetAI().IssueMoveTarget(Point(), sky.player.GetSystem());
	flagship.SetCommands(Command::STOP);
	flagship.SetVelocity(Point(0., 1.));
	CHECK( sky.Seen().empty() );
	flagship.SetVelocity(Point());
	CHECK( sky.Seen() == Texts{"Stopped."} );
	// It lay still already.
	flagship.SetCommands(Command());
	CHECK( sky.Seen().empty() );
}

TEST_CASE( "A ship that only holds its position does not say after each push that it stopped", "[layer][signs]" ) {
	World();
	Sky sky;
	sky.engine.GetAI().UpdateKeys(sky.player, Command::HOLD_POSITION);
	sky.player.Flagship()->SetCommands(Command::STOP);
	CHECK( sky.Seen().empty() );
}

TEST_CASE( "That the jump begins is told", "[layer][signs]" ) {
	World();
	Sky sky;
	Ship &flagship = *sky.player.Flagship();
	flagship.SetTargetSystem(GameData::Systems().Get("There"));
	std::vector<Visual> visuals;
	std::list<std::shared_ptr<Flotsam>> flotsam;
	constexpr int MINUTE = 3600;
	for(int frame = 0; frame < MINUTE && !flagship.IsEnteringHyperspace(); ++frame)
	{
		Command jump = frame ? Command() : Command::JUMP;
		sky.engine.GetAI().UpdateKeys(sky.player, jump);
		Command command;
		sky.engine.GetAI().MovePlayer(flagship, jump, command);
		flagship.SetCommands(command);
		flagship.Move(visuals, flotsam);
	}
	CHECK( sky.Seen() == Texts{"Entering hyperspace."} );
}

TEST_CASE( "Too little fuel for a jump is told", "[layer][signs]" ) {
	World();
	Sky sky;
	sky.player.Flagship()->TransferFuel(201., nullptr);
	CHECK( sky.Seen() == Texts{"Not enough fuel for a hyperspace jump."} );
	// The game has a message for it when the ship tries.
	sky.player.TravelPlan() = {GameData::Systems().Get("There")};
	CHECK( sky.Seen().empty() );
}

TEST_CASE( "What becomes of the ships that the player fights is told, and of its own", "[layer][signs]" ) {
	World();
	Sky sky;
	const std::shared_ptr<Ship> enemy = sky.Target();
	sky.Happens(enemy, ShipEvent::DISABLE);
	CHECK( sky.Seen() == Texts{"Quicksilver is disabled."} );
	sky.engine.Events().clear();
	sky.Happens(enemy, ShipEvent::DISABLE | ShipEvent::DESTROY);
	CHECK( sky.Seen() == Texts{"Quicksilver is destroyed."} );
	sky.engine.Events().clear();
	enemy->SetIsYours();
	sky.Happens(enemy, ShipEvent::DISABLE | ShipEvent::DESTROY);
	CHECK( sky.Seen().empty() );
	sky.Happens(enemy, ShipEvent::DISABLE);
	CHECK( sky.Seen() == Texts{"Your ship Quicksilver is disabled."} );
}

TEST_CASE( "That the ship is cloaked is told, and that it no longer is", "[layer][signs]" ) {
	World();
	Sky sky("Twin");
	sky.player.Flagship()->SetCloaked();
	const std::vector<Alarm::Sign> signs = Signs::Look(sky.engine, sky.player, Words);
	REQUIRE( signs.size() == 1 );
	CHECK( signs[0].text == "Your ship is cloaked." );
	CHECK( signs[0].over == "Your ship is no longer cloaked." );
}

TEST_CASE( "A target that cloaks is out of sight", "[layer][signs]" ) {
	World();
	Sky sky;
	const std::shared_ptr<Ship> target = sky.Target("Twin");
	target->SetCloaked();
	REQUIRE( target->IsCloaked() );
	CHECK( sky.Seen() == Texts{"Quicksilver, out of sight"} );
}

TEST_CASE( "A target that lands is out of sight", "[layer][signs]" ) {
	World();
	Sky sky;
	const std::shared_ptr<Ship> target = sky.Target();
	target->SetPlanet(GameData::Planets().Get("Home"));
	CHECK( sky.Seen() == Texts{"Quicksilver, out of sight"} );
	// Nobody sees that in another system.
	target->SetSystem(GameData::Systems().Get("There"));
	CHECK( sky.Seen().empty() );
}

TEST_CASE( "A ship of the fleet that cannot go along is named when the jump begins", "[layer][signs]" ) {
	World();
	Sky sky;
	sky.Escort("Lame Duck", "Twin");
	sky.engine.Place();
	CHECK( sky.Seen().empty() );
	sky.player.Flagship()->SetCommands(Command::JUMP);
	CHECK( sky.Seen() == Texts{"cannot jump: Lame Duck"} );
}

TEST_CASE( "Who is not ready for the jump is named once the ship of the player waits", "[layer][signs]" ) {
	World();
	Sky sky;
	const System *there = GameData::Systems().Get("There");
	const std::shared_ptr<Ship> escort = sky.Escort("Slowpoke");
	sky.engine.Place();
	escort->SetTargetSystem(there);
	escort->Place(Point(100., 0.), Point(), Angle(90.));
	Ship &flagship = *sky.player.Flagship();
	flagship.SetTargetSystem(there);
	flagship.SetCommands(Command::JUMP | Command::WAIT);
	// It has to turn as well.
	flagship.Place(Point(50., 0.), Point(), Angle(90.));
	CHECK( sky.Seen().empty() );
	flagship.Place(Point(50., 0.), Point(), Angle(0.));
	CHECK( sky.Seen() == Texts{"not ready to jump: Slowpoke"} );
}

TEST_CASE( "Who attacks the fleet is told, the nearest first", "[layer][signs]" ) {
	World();
	Sky sky;
	const std::vector<std::shared_ptr<Ship>> pirates = {sky.Escort("Rusty", "Far Raider"),
		sky.Escort("Quicksilver", "Raider")};
	// The engine knows only of the fleet that it has placed, and a ship that has its place already it leaves there.
	for(const std::shared_ptr<Ship> &ship : sky.player.Ships())
		ship->SetIsPlaced();
	sky.engine.Place();
	for(const std::shared_ptr<Ship> &pirate : pirates)
	{
		pirate->SetIsYours(false);
		pirate->SetGovernment(GameData::Governments().Get("Pirate"));
	}
	CHECK( sky.Seen().empty() );
	for(const std::shared_ptr<Ship> &pirate : pirates)
		pirate->SetTargetShip(sky.player.FlagshipPtr());
	CHECK( sky.Seen() == Texts{"Quicksilver, Raider, Pirate, 400 north", "Rusty, Far Raider, Pirate, 900 north"} );
}
// #endregion unit tests



} // test namespace
