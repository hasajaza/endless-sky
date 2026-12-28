/* pilot.h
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

#pragma once

#include "../../../../source/GameData.h"
#include "../../../../source/image/ImageBuffer.h"
#include "../../../../source/image/Mask.h"
#include "../../../../source/image/MaskManager.h"
#include "../../../../source/PlayerInfo.h"
#include "../../../../source/Preferences.h"
#include "../../../../source/Ship.h"
#include "../../../../source/image/Sprite.h"
#include "../../../../source/image/SpriteSet.h"
#include "../../../../source/System.h"
#include "universe.h"

#include <algorithm>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>



// A small world: a ship with a launcher, one with two of the same name, and one with nothing; a system and a planet to
// be at, and what the game explains.
inline void World()
{
	static UniverseObjects universe;
	static std::once_flag isLoaded;
	GameData::SetUniverse(universe);
	std::call_once(isLoaded, [] { Load(universe, R"(
color "illegal job: unselected" .75 .25 .25 0.
tip "ship: shields:"
	`Total shield strength.`
tip "cargo:"
	`Tons of cargo.`
outfit "Missile"
	category "Ammunition"
outfit "Launcher"
	category "Secondary Weapons"
	"gun ports" -1
	description "It fires missiles."
	weapon
		icon "icon/missile"
		ammo "Missile"
		homing 4
		velocity 10
		lifetime 50
		reload 100
outfit "Cannon"
	category "Guns"
	"gun ports" -1
	weapon
		"hull damage" 600
		"firing energy" 60
		velocity 10
		lifetime 30
outfit "Rifle"
	category "Guns"
	"gun ports" -1
	weapon
		"firing energy" 1000
		velocity 10
		lifetime 90
outfit "Turret"
	category "Turrets"
	"turret mounts" -1
	weapon
		"turret turn" 1
		"ion damage" 5
outfit "Jump Drive"
	category "Systems"
	"jump drive" 1
	"jump fuel" 200
	"jump range" 100
outfit "Old Launcher"
	"display name" "Launcher"
	category "Secondary Weapons"
	"gun ports" -1
	weapon
		icon "icon/missile"
		ammo "Missile"
ship "Test"
	sprite "ship/raider"
	attributes
		category "Transport"
		mass 100
		drag 2
		hull 1000
		shields 500
		"energy capacity" 100
		"fuel capacity" 300
		"heat dissipation" 1
		"cargo scan power" 25
		"outfit scan power" 25
		"silent scans" 1
		"cargo space" 50
		bunks 3
		"required crew" 1
		thrust 10
		turn 100
		hyperdrive 1
		"jump fuel" 100
		"gun ports" 1
	outfits
		"Launcher"
		"Missile" 3
	gun 0 -10 "Launcher"
ship "Twin"
	sprite "ship/raider"
	attributes
		category "Transport"
		mass 100
		drag 2
		hull 1000
		bunks 3
		"required crew" 1
		"gun ports" 2
		"turret mounts" 1
		cloak 1
	outfits
		"Launcher"
		"Old Launcher"
		"Missile" 3
		"Turret"
	gun 0 -10 "Launcher"
	gun 0 10 "Old Launcher"
	turret 0 0 "Turret"
		blindspot -90 90
ship "Gunner"
	sprite "ship/raider"
	attributes
		category "Interceptor"
		mass 100
		drag 2
		hull 1000
		bunks 1
		"required crew" 1
		"gun ports" 3
		"energy capacity" 100
		"cargo scan power" 9
		"outfit scan power" 25
		"silent scans" 1
	outfits
		"Cannon"
		"Launcher"
		"Missile" 3
		"Rifle"
	gun 0 -10 "Cannon"
	gun 0 0 "Rifle"
	gun 0 10 "Launcher"
ship "Raider"
	sprite "ship/raider"
	attributes
		category "Interceptor"
		mass 100
		drag 2
		hull 1000
		bunks 1
		"required crew" 1
	position 0 -400
ship "Far Raider"
	attributes
		category "Interceptor"
		mass 100
		drag 2
		hull 1000
		bunks 1
		"required crew" 1
	position 0 -900
ship "Racer"
	sprite "ship/raider"
	attributes
		category "Interceptor"
		mass 100
		drag 2
		hull 1000
		bunks 1
		"required crew" 1
		"energy capacity" 100
		thrust 100
		turn 300
category "bay type"
	"Fighter"
ship "Wasp"
	sprite "ship/raider"
	attributes
		category "Fighter"
		thrust 10
		turn 100
		mass 40
		drag 1
		hull 100
		bunks 1
		"required crew" 1
ship "Hive"
	sprite "ship/raider"
	attributes
		category "Transport"
		mass 100
		drag 2
		hull 1000
		bunks 3
		"required crew" 1
		"fuel capacity" 300
		hyperdrive 1
		"jump fuel" 100
	bay "Fighter" 0 0
formation "Vic"
phrase "greeting"
	word
		"Nice day."
phrase "plea"
	word
		"Patch us up."
phrase "surrender"
	word
		"We surrender."
fleet "Talkers"
	government "Merchant"
	cargo 0
	variant
		"Test"
system "Busy"
	pos 0 100
	habitable 100
	link "Here"
	fleet "Talkers" 100
system "Far"
	pos 0 500
	habitable 100
system "Here"
	pos 0 0
	habitable 100
	government "Republic"
	link "There"
	object "Home"
		sprite "planet/home"
		distance 1000
		period 100
system "There"
	pos 0 -100
	habitable 100
	link "Here"
planet "Home"
	port
		recharges all
		services all
outfitter "Guns"
	"Cannon"
outfitter "Rifles"
	"Cannon"
	"Rifle"
shipyard "Yard"
	"Wasp"
system "Bazaar"
	pos 500 0
	habitable 100
	government "Republic"
	object "Stall"
		sprite "planet/market"
		distance 1000
		period 100
	object "Booth"
		sprite "planet/market"
		distance 2000
		period 100
system "Corner"
	pos 500 200
	habitable 100
	government "Merchant"
	object "Kiosk"
		sprite "planet/market"
		distance 1000
		period 100
planet "Stall"
	port
		recharges all
		services all
	outfitter "Guns"
planet "Booth"
	port
		recharges all
		services all
	outfitter "Guns"
	shipyard "Yard"
planet "Kiosk"
	port
		recharges all
		services all
	outfitter "Rifles"
system "Rim"
	pos 2000 0
	habitable 100
	government "Republic"
	object "Gate"
		sprite "planet/home"
		distance 1000
		period 100
system "Core"
	pos 3000 0
	habitable 100
	government "Republic"
	object "Gate"
		sprite "planet/home"
		distance 1000
		period 100
wormhole "Gate"
	mappable
	link "Rim" "Core"
	link "Core" "Rim"
planet "Gate"
	wormhole "Gate"
system "Shut"
	inaccessible
	pos 4000 0
	habitable 100
	government "Republic"
	object "Bunker"
		sprite "planet/home"
		distance 1000
		period 100
planet "Bunker"
	port
		recharges all
		services all
government "Escort"
government "Republic"
government "Pirate"
	"player reputation" -10
	"hostile disabled hail" "surrender"
government "Merchant"
	"friendly hail" "greeting"
	"friendly disabled hail" "plea"
	"attitude toward"
		"Pirate" -1
)");
		// A planet without a picture is not there for anybody, and a ship without one counts as cloaked.
		ImageBuffer picture;
		picture.Allocate(1, 1);
		SpriteSet::Modify("planet/home")->LoadDimensions(picture);
		SpriteSet::Modify("planet/market")->LoadDimensions(picture);
		SpriteSet::Modify("ship/raider")->LoadDimensions(picture);
		// What has no outline cannot be hit.
		constexpr int SIDE = 40;
		ImageBuffer square;
		square.Allocate(SIDE, SIDE);
		std::fill_n(square.Pixels(), SIDE * SIDE, 0xFFFFFFFF);
		std::vector<Mask> outline(1);
		outline.front().Create(square, 0, "ship/raider");
		GameData::GetMaskManager().SetMasks(SpriteSet::Get("ship/raider"), std::move(outline));
	});
	// Who the government of the player is, and who is an enemy.
	GameData::FinishLoading();
	// The settings of a new installation, whatever another test did with them.
	Preferences::Init();
}

// A player with a ship of that world, called "Pebble", and with more credits than the display writes out.
struct Pilot {
	explicit Pilot(const std::string &model = "Test")
	{
		player.SetSystem(*GameData::Systems().Get("Here"));
		player.Accounts().AddCredits(1234567);
		player.BuyShip(GameData::Ships().Get(model), "Pebble");
		player.Flagship()->Recharge();
		// The game does this at take-off.
		player.Flagship()->Cargo().SetBunks(2);
	}

	// Another ship close by, that becomes the target.
	std::shared_ptr<Ship> Target(const std::string &model = "Test")
	{
		auto ship = std::make_shared<Ship>(*GameData::Ships().Get(model));
		ship->SetGivenName("Quicksilver");
		ship->SetSystem(player.GetSystem());
		ship->SetGovernment(GameData::Governments().Get("Merchant"));
		ship->Recharge();
		player.Flagship()->SetTargetShip(ship);
		return ship;
	}

	// One more ship in the fleet.
	std::shared_ptr<Ship> Escort(const std::string &name, const std::string &model = "Test")
	{
		auto ship = std::make_shared<Ship>(*GameData::Ships().Get(model));
		ship->SetGivenName(name);
		ship->SetSystem(player.GetSystem());
		ship->SetGovernment(GameData::PlayerGovernment());
		ship->Recharge();
		player.CaptureShip(ship);
		return ship;
	}


	PlayerInfo player;
};
