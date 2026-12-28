/* test_gauges.cpp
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
#include "../../../../source/layer/Gauges.h"

// ... and any system includes needed for the test file.
#include "../../../../source/AmmoDisplay.h"
#include "../../../../source/Command.h"
#include "../../../../source/DamageProfile.h"
#include "../../../../source/GameData.h"
#include "../../../../source/Information.h"
#include "../../../../source/Outfit.h"
#include "pilot.h"
#include "../../../../source/Planet.h"
#include "../../../../source/PlayerInfo.h"
#include "screens.h"
#include "../../../../source/Ship.h"
#include "../../../../source/System.h"

#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
using Texts = std::vector<std::string>;

// What the display shows a pilot on the way to Sol.
struct Board : Pilot {
	explicit Board(const std::string &model = "Test")
		: Pilot(model), weapons(player)
	{
		weapons.Update(*player.Flagship());
		display.SetString("navigation mode", "Hyperspace:");
		display.SetString("destination", "Sol");
		display.SetString("location", "Here");
		display.SetString("credits", "1.234M credits");
	}

	std::vector<Read::Value> Values() const { return Gauges::Look(display, weapons, player, Words); }

	Texts Said() const
	{
		Texts texts;
		for(const Read::Value &value : Values())
			texts.push_back(value.text);
		return texts;
	}

	std::string Value(const std::string &name) const
	{
		const std::vector<Read::Value> values = Values();
		const auto it = std::ranges::find(values, name, &Read::Value::name);
		return it == values.end() ? std::string() : it->text;
	}


	AmmoDisplay weapons;
	Information display;
};
// #endregion mock data



// #region unit tests
TEST_CASE( "In flight the state of the ship comes first, and where it is last", "[layer][gauges]" ) {
	World();
	const Texts texts = {"shields 100%", "hull 100%", "energy 100%", "heat 0%", "fuel 100%, jumps left: 3", "Launcher, 3",
		"disabled at 37%", "speed 0 of 300", "facing north", "cargo 0 of 50 tons", "passengers 0 of 2", "Hyperspace: Sol",
		"Here", "1,234,567 credits"};
	CHECK( Board().Said() == texts );
}

TEST_CASE( "The shields and the hull of both ships stand together, those of the target first", "[layer][gauges]" ) {
	World();
	Board board;
	const std::shared_ptr<Ship> target = board.Target();
	board.display.SetString("target crew", "12");
	board.display.SetString("target turnrate", "90 ");
	Texts said = board.Said();
	said.resize(4);
	CHECK( said == Texts{"target shields 100%", "target hull 100%", "shields 100%", "hull 100%"} );
	CHECK( board.Value("display: target disabled hull") == "target disabled at 37%" );
	CHECK( board.Value("display: target crew") == "target crew 12" );
	CHECK( board.Value("display: target turnrate") == "target turning 90" );
	// What the scanners do not tell is not there.
	CHECK( board.Value("display: target fuel").empty() );

	target->Disable();
	CHECK( board.Value("display: target hull").ends_with("%, disabled") );
	// In another system the display shows nothing of it but who it is.
	target->SetSystem(nullptr);
	CHECK( board.Said().front() == "shields 100%" );
}

TEST_CASE( "Of a target of the fleet as much is told as of the ship of the player", "[layer][gauges]" ) {
	World();
	Board board;
	const std::shared_ptr<Ship> wing = board.Escort("Wing");
	board.player.Flagship()->SetTargetShip(wing);
	wing->TransferFuel(150., nullptr);
	const Texts texts = {"target shields 100%", "target hull 100%", "target energy 100%", "target heat 0%",
		"target fuel 50%, jumps left: 1", "shields 100%", "hull 100%"};
	board.display.SetString("target fuel", "150");
	for(const System *system : {board.player.GetSystem(), GameData::Systems().Get("There")})
	{
		wing->SetSystem(system);
		Texts said = board.Said();
		said.resize(7);
		CHECK( said == texts );
		// The scanners tell that in another way.
		CHECK( board.Value("display: target fuel").empty() );
	}
	wing->Destroy();
	CHECK( board.Said().front() == "shields 100%" );
}

TEST_CASE( "How far a scan of the target has come is said, and that it is too far away to go on", "[layer][gauges]" ) {
	World();
	Board board;
	const std::shared_ptr<Ship> target = board.Target();
	CHECK( board.Value("layer: cargo scan").empty() );
	// The game counts the scanners of a ship that joins the fleet.
	const std::shared_ptr<Ship> scout = board.Escort("Scout");
	scout->SetTargetShip(target);
	scout->SetCommands(Command::SCAN);
	scout->Scan(board.player);
	CHECK( board.Value("layer: cargo scan").starts_with("cargo scan ") );
	CHECK( board.Value("layer: outfit scan").ends_with('%') );
	// To the display a scanner that does not work reaches nothing.
	scout->Disable();
	CHECK( board.Value("layer: outfit scan").ends_with("%, out of range") );
}

TEST_CASE( "Who the target is the display says, also where it is out of sight", "[layer][gauges]" ) {
	World();
	Board board;
	const std::shared_ptr<Ship> target = board.Target();
	board.display.SetString("target name", "Quicksilver");
	board.display.SetString("target type", "Sparrow");
	board.display.SetString("mission target", "(mission target)");
	// Such as one that explodes: that is still seen.
	CHECK( Gauges::Target(board.display, board.player, Words) == "Quicksilver, Sparrow, (mission target)" );
	target->SetSystem(nullptr);
	CHECK( Gauges::Target(board.display, board.player, Words).ends_with("(mission target), out of sight") );
}

TEST_CASE( "Of a ship without shields nothing is said of them", "[layer][gauges]" ) {
	World();
	Board board("Twin");
	const std::shared_ptr<Ship> target = board.Target("Twin");
	Texts said = board.Said();
	said.resize(2);
	CHECK( said == Texts{"target hull 100%", "hull 100%"} );
}

TEST_CASE( "The secondary weapon that is chosen says so", "[layer][gauges]" ) {
	World();
	Board board;
	board.player.SelectNextSecondary();
	CHECK( board.Value("Launcher") == "Launcher, 3, chosen" );
	// One that needs no ammunition has no number.
	CHECK( Gauges::Weapon(*GameData::Outfits().Get("Launcher"), -1) == "Launcher" );
}

TEST_CASE( "A turret that points where it cannot fire is told", "[layer][gauges]" ) {
	World();
	CHECK( Board().Value("layer: blind turrets").empty() );
	CHECK( Board("Twin").Value("layer: blind turrets") == "turrets that cannot fire that way: 1 of 1" );
}

TEST_CASE( "What works on a ship stands behind its hull", "[layer][gauges]" ) {
	World();
	Board board;
	Ship &ship = *board.player.Flagship();
	ship.TakeDamage(DamageProfile(ship, *GameData::Outfits().Get("Turret")->GetWeapon(), 1.).CalculateDamage(), nullptr);
	CHECK( board.Value("display: hull") == "hull 100%, ionized" );
}

TEST_CASE( "Two weapons with the same name are told apart by their number", "[layer][gauges]" ) {
	World();
	Read now({}, Words);
	now.Insert(now.values.end(), Board("Twin").Values());
	std::erase_if(now.values, [](const Read::Value &value) { return value.name != "Launcher"; });
	REQUIRE( now.values.size() == 2 );
	CHECK( now.values.front().number == 0 );
	CHECK( now.values.back().number == 1 );
}

TEST_CASE( "On a planet where that is comes first, and nothing of flying", "[layer][gauges]" ) {
	World();
	Board board;
	board.player.SetPlanet(GameData::Planets().Get("Home"));
	board.display.SetString("navigation mode", "Landed on:");
	board.display.SetString("destination", "Home");
	const Texts texts = {"Landed on: Home", "Here", "1,234,567 credits", "shields 100%", "hull 100%", "energy 100%",
		"heat 0%", "fuel 100%, jumps left: 3", "Launcher, 3", "disabled at 37%"};
	CHECK( board.Said() == texts );
	// Coming back from a shop only the first of these can be news.
	const std::vector<Read::Value> values = board.Values();
	CHECK( std::ranges::count(values, false, &Read::Value::isQuiet) == 3 );
	CHECK_FALSE( values[2].isQuiet );
}

TEST_CASE( "Each value comes with what the game explains of it, if it does", "[layer][gauges]" ) {
	World();
	std::map<std::string, std::string> explained = {{"display: shields", "Total shield strength."},
		{"layer: cargo", "Tons of cargo."}, {"Launcher", "It fires missiles."}};
	for(const Read::Value &value : Board().Values())
	{
		CHECK( value.isUnder );
		CHECK( Wording::Plain(value.explanation.value_or("")) == explained[value.name] );
	}
}

TEST_CASE( "Without a ship there is only where the player is", "[layer][gauges]" ) {
	World();
	PlayerInfo player;
	const AmmoDisplay weapons(player);
	const std::vector<Read::Value> values = Gauges::Look({}, weapons, player, Words);
	REQUIRE( values.size() == 1 );
	CHECK( values.front().text == "0 credits" );
}
// #endregion unit tests



} // test namespace
