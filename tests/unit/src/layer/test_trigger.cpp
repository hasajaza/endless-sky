/* test_trigger.cpp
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
#include "../../../../source/layer/Trigger.h"

// ... and any system includes needed for the test file.
#include "../../../../source/Command.h"
#include "../../../../source/Engine.h"
#include "../../../../source/FireCommand.h"
#include "../../../../source/GameData.h"
#include "../../../../source/Minable.h"
#include "../../../../source/Outfit.h"
#include "pilot.h"
#include "../../../../source/Point.h"
#include "../../../../source/Projectile.h"
#include "screens.h"
#include "../../../../source/Ship.h"
#include "../../../../source/Visual.h"

#include <memory>
#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
const std::string TOO_FAR = "Your target is out of range.";
const std::string NOTHING = "Nothing changes here.";

// By default with a cannon that reaches 300, a rifle that reaches 900 and takes more energy than there is, a launcher
// that reaches 500, and scanners for cargo and outfits that reach 300 and 500.
struct Gunner : Pilot {
	explicit Gunner(const std::string &model = "Gunner")
		: Pilot(model), engine(player)
	{
	}

	std::string Uses(const Command &command) const
	{
		return Trigger::Refusal(command, engine, player, Words);
	}

	// So far from the target, and coming closer by this in a frame. A ship that is placed somewhere has no target.
	void Aim(const std::shared_ptr<Ship> &target, double distance, double speed = 0.)
	{
		player.Flagship()->Place(Point(distance, 0.), Point(-speed, 0.));
		player.Flagship()->SetTargetShip(target);
	}


	Engine engine;
};
// #endregion mock data



// #region unit tests
TEST_CASE( "A key that fires or scans says what the ship has not got", "[layer][trigger]" ) {
	World();
	Gunner bare("Raider");
	for(const Command &command : {Command::PRIMARY, Command::SECONDARY})
		CHECK( bare.Uses(command) == "Your ship has no weapon for that." );
	CHECK( Gunner().Uses(Command::SECONDARY) == "No secondary weapon chosen." );
	CHECK( bare.Uses(Command::SCAN) == "Your ship has no scanner for ships." );
	// The key is not for the other ships.
	bare.Escort("Scout");
	CHECK( bare.Uses(Command::SCAN) == "Your ship has no scanner for ships." );
}

TEST_CASE( "A key that fires says why nothing leaves the ship", "[layer][trigger]" ) {
	World();
	Gunner gunner;
	Ship &flagship = *gunner.player.Flagship();
	gunner.player.SelectNextSecondary();
	flagship.AddOutfit(GameData::Outfits().Get("Missile"), -3);
	CHECK( gunner.Uses(Command::SECONDARY) == "Your ship has no ammunition for that." );
	flagship.ExpendAmmo(*GameData::Outfits().Get("Cannon")->GetWeapon());
	CHECK( gunner.Uses(Command::PRIMARY) == "Your ship has too little energy for that." );
	flagship.Recharge();
	CHECK( gunner.Uses(Command::PRIMARY).empty() );
}

TEST_CASE( "A ship that fires and scans nothing at all changes nothing", "[layer][trigger]" ) {
	World();
	Gunner gunner;
	const std::shared_ptr<Ship> target = gunner.Target();
	gunner.player.SelectNextSecondary();
	const auto Says = [&gunner](const std::string &text) {
		for(const Command &command : {Command::PRIMARY, Command::SECONDARY, Command::SCAN})
			CHECK( gunner.Uses(command) == text );
	};
	Says("");
	gunner.engine.TogglePause();
	Says(NOTHING);
	gunner.engine.TogglePause();
	gunner.player.Flagship()->Disable();
	Says(NOTHING);
	// The only gun of this one points where it cannot fire.
	CHECK( Gunner("Twin").Uses(Command::PRIMARY) == NOTHING );
}

TEST_CASE( "The key of a launcher says that it still loads", "[layer][trigger]" ) {
	World();
	Gunner gunner("Test");
	Ship &flagship = *gunner.player.Flagship();
	gunner.player.SelectNextSecondary();
	const std::shared_ptr<Ship> target = gunner.Target();
	gunner.Aim(target, 200.);
	CHECK( gunner.Uses(Command::SECONDARY).empty() );
	FireCommand fire;
	fire.SetHardpoints(1, 0);
	fire.SetFire(0);
	flagship.SetCommands(fire);
	std::vector<Projectile> shots;
	std::vector<Visual> visuals;
	flagship.Fire(shots, visuals, nullptr);
	REQUIRE( shots.size() == 1 );
	CHECK( gunner.Uses(Command::SECONDARY) == "Your weapon is still loading." );
	gunner.Aim(target, 600.);
	CHECK( gunner.Uses(Command::SECONDARY) == TOO_FAR );
}

TEST_CASE( "A key that fires says that the target is out of range of what the ship fires", "[layer][trigger]" ) {
	World();
	Gunner gunner;
	gunner.player.SelectNextSecondary();
	const std::shared_ptr<Ship> target = gunner.Target();
	const auto Says = [&](const Command &command, double distance, double speed, const std::string &text) {
		gunner.Aim(target, distance, speed);
		CHECK( gunner.Uses(command) == text );
	};
	Says(Command::PRIMARY, 200., 0., "");
	Says(Command::PRIMARY, 400., 0., TOO_FAR);
	Says(Command::SECONDARY, 400., 0., "");
	Says(Command::SECONDARY, 600., 0., TOO_FAR);
	// What the cannon fires goes along with the ship for 30 frames, a missile does not.
	Says(Command::PRIMARY, 400., 5., "");
	Says(Command::PRIMARY, 200., -5., TOO_FAR);
	Says(Command::SECONDARY, 600., 5., TOO_FAR);
}

TEST_CASE( "What a key fires can be for an asteroid, and a missile needs a target", "[layer][trigger]" ) {
	World();
	Gunner gunner;
	gunner.player.SelectNextSecondary();
	CHECK( gunner.Uses(Command::PRIMARY).empty() );
	CHECK( gunner.Uses(Command::SECONDARY) == "No target." );
	const auto asteroid = std::make_shared<Minable>();
	gunner.Aim(nullptr, 400.);
	gunner.player.Flagship()->SetTargetAsteroid(asteroid);
	CHECK( gunner.Uses(Command::PRIMARY) == TOO_FAR );
	CHECK( gunner.Uses(Command::SECONDARY).empty() );
}

TEST_CASE( "The key to scan says why the scan goes no further", "[layer][trigger]" ) {
	World();
	Gunner gunner;
	CHECK( gunner.Uses(Command::SCAN) == "No target." );
	const std::shared_ptr<Ship> target = gunner.Target();
	gunner.Aim(target, 600.);
	CHECK( gunner.Uses(Command::SCAN) == TOO_FAR );
	gunner.Aim(target, 400.);
	CHECK( gunner.Uses(Command::SCAN).empty() );
}

TEST_CASE( "What another ship has scanned is known to the key to scan as well", "[layer][trigger]" ) {
	World();
	Gunner gunner;
	const std::shared_ptr<Ship> target = gunner.Target();
	gunner.Aim(target, 400.);
	const std::shared_ptr<Ship> scout = gunner.Escort("Scout", "Gunner");
	const auto Scan = [&gunner, &scout, &target](double distance) {
		scout->Place(Point(distance, 0.));
		scout->SetTargetShip(target);
		scout->SetCommands(Command::SCAN);
		// No scan takes longer than ten seconds.
		for(int i = 0; i < 600; ++i)
			scout->Scan(gunner.player);
	};
	// The scanner for the cargo does not reach as far, so only that is left.
	Scan(400.);
	CHECK( gunner.Uses(Command::SCAN) == TOO_FAR );
	Scan(200.);
	CHECK( gunner.Uses(Command::SCAN) == NOTHING );
}

TEST_CASE( "Of a target that nothing reaches is said what became of it", "[layer][trigger]" ) {
	World();
	Gunner gunner;
	gunner.player.SelectNextSecondary();
	const std::shared_ptr<Ship> target = gunner.Target();
	const auto Says = [&gunner](const std::string &text) {
		for(const Command &command : {Command::PRIMARY, Command::SECONDARY, Command::SCAN})
			CHECK( gunner.Uses(command) == text );
	};
	target->Destroy();
	Says("Quicksilver is destroyed.");
	target->SetSystem(GameData::Systems().Get("There"));
	Says("Quicksilver, out of sight");
	// Without a picture a ship counts as cloaked once it is placed.
	const std::shared_ptr<Ship> cloaked = gunner.Target();
	cloaked->Place();
	Says("Quicksilver, out of sight");
}
// #endregion unit tests



} // test namespace
