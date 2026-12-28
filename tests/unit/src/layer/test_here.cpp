/* test_here.cpp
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
#include "../../../../source/layer/Here.h"

// ... and any system includes needed for the test file.
#include "../../../../source/AI.h"
#include "../../../../source/Command.h"
#include "../../../../source/Engine.h"
#include "../../../../source/GameData.h"
#include "pilot.h"
#include "../../../../source/Planet.h"
#include "../../../../source/PlayerInfo.h"
#include "saved.h"
#include "screens.h"
#include "../../../../source/Ship.h"
#include "../../../../source/StellarObject.h"
#include "../../../../source/System.h"
#include "../../../../source/SystemEntry.h"

#include <optional>
#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
// What there is to say where the player is not waited for.
const std::string NOT_KEPT = "not kept";

struct Saved : Loaded {
	using Loaded::Loaded;

	// Why the player is waited for, whose ship comes out of a jump or has taken off.
	std::string Arrives(SystemEntry entry = SystemEntry::HYPERDRIVE)
	{
		engine.Place();
		player.SetSystemEntry(entry);
		player.Flagship()->Place();
		// Who has not moved yet is not there for anybody.
		engine.Go();
		engine.Wait();
		engine.Step(true);
		return Reasons();
	}

	std::string Reasons()
	{
		const std::optional<std::vector<std::string>> reasons = Here::Arrival(engine, player, Words);
		return reasons ? Wording::Sentences(*reasons) : NOT_KEPT;
	}

	// The key to jump, with a route if there is none yet.
	void Jump()
	{
		const System *there = GameData::Systems().Get("There");
		player.Visit(*there);
		if(!player.HasTravelPlan())
			player.TravelPlan() = {there};
		Command jump = Command::JUMP;
		Command command;
		engine.GetAI().MovePlayer(*player.Flagship(), jump, command);
	}

	std::string Told()
	{
		return Here::Tell(engine, player, Words);
	}
};
// #endregion mock data



// #region unit tests
TEST_CASE( "A mission asks for the player where nothing but the landing is left of it", "[layer][here]" ) {
	World();
	CHECK( Saved(Mission()).Arrives() == "Mission on Home" );
	CHECK( Saved(Mission("\tstopover Home\n")).Arrives() == "Mission on Home" );
	CHECK( Saved(Mission("\twaypoint There\n")).Arrives().empty() );
	CHECK( Saved(Mission("\tfailed\n")).Arrives().empty() );
}

TEST_CASE( "A bounty does not send the player to who pays for it before it is won", "[layer][here]" ) {
	World();
	const std::string bounty = Somebody("succeed 128", "There");
	CHECK( Saved(Mission(bounty)).Arrives().empty() );
	CHECK( Saved(Mission(bounty + Somebody("accompany", "There"))).Arrives().empty() );
	// It is here.
	const std::string reasons = Saved(Mission(Somebody("succeed 128", "Here"))).Arrives();
	CAPTURE( reasons );
	CHECK( reasons.starts_with("Mission target: Abaddon. Enemies, 1, ") );
}

TEST_CASE( "A mission asks for the player also when who comes along is still on the way", "[layer][here]" ) {
	World();
	CHECK( Saved(Mission(Somebody("accompany", "There"))).Arrives() == "Mission on Home" );
	const std::string cargo = "\tcargo eggs 5\n";
	const std::string escort = "ship Test\n\tname Slowpoke\n\tuuid a6a1818b-b57b-4a4c-a9ff-be140eb47af8\n"
		"\tsystem There\n\tattributes\n\t\t\"cargo space\" 50\n\"mission cargo\"\n\t\"player ships\"\n"
		"\t\t8fdba276-5761-4c5c-b2fb-27881ebb9bac a6a1818b-b57b-4a4c-a9ff-be140eb47af8 5\n";
	CHECK( Saved(Mission(cargo) + escort).Arrives() == "Mission on Home" );
}

TEST_CASE( "The player is waited for where the ship does not go on by itself, or where somebody is", "[layer][here]" ) {
	World();
	// Nothing has just come here.
	Saved still;
	CHECK( still.Reasons() == NOT_KEPT );
	CHECK( Saved().Arrives().empty() );
	CHECK( Saved().Arrives(SystemEntry::TAKE_OFF) == NOT_KEPT );
	CHECK( Saved(Mission()).Arrives(SystemEntry::TAKE_OFF) == NOT_KEPT );
	Saved enemy(Mission(Somebody("evade", "Here")));
	CHECK( enemy.Arrives(SystemEntry::TAKE_OFF).starts_with("Mission target: Abaddon. Enemies, 1, ") );
}

TEST_CASE( "A ship on its route is kept only where something asks for the player", "[layer][here]" ) {
	World();
	for(const bool hasMission : {true, false})
	{
		Saved saved(hasMission ? Mission() : std::string());
		saved.Jump();
		CHECK( saved.Arrives() == (hasMission ? "Mission on Home" : NOT_KEPT) );
	}
}

TEST_CASE( "The semicolon says the system and the mission there", "[layer][here]" ) {
	World();
	Saved saved(Mission());
	CHECK( saved.Told() == "Here, Republic. Mission on Home" );
}

TEST_CASE( "The semicolon says how far the fuel goes along the route, and where there is more", "[layer][here]" ) {
	World();
	Saved saved;
	const System &here = *saved.player.GetSystem();
	const System &there = *GameData::Systems().Get("There");
	saved.player.Visit(there);
	saved.player.TravelPlan() = {&here, &there};
	CHECK( saved.Told() == "Here, Republic. Route to Here, jumps: 2, fuel for 2, next: There" );
	saved.player.Flagship()->TransferFuel(150., nullptr);
	CHECK( saved.Told() == "Here, Republic. Route to Here, jumps: 2, fuel for 1, next: There. Fuel on Home" );
	saved.player.Flagship()->Recharge();
	saved.player.SetTravelDestination(GameData::Planets().Get("Home"));
	CHECK( saved.Told().find("Route to Home, Here, jumps: 2") != std::string::npos );
	saved.Jump();
	CHECK( saved.Told().ends_with("Jumping to There") );
}
// #endregion unit tests



} // test namespace
