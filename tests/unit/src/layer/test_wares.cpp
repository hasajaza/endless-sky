/* test_wares.cpp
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
#include "../../../../source/layer/Wares.h"

// ... and any system includes needed for the test file.
#include "../../../../source/GameData.h"
#include "../../../../source/Government.h"
#include "../../../../source/Outfit.h"
#include "pilot.h"
#include "../../../../source/Planet.h"
#include "../../../../source/PlayerInfo.h"
#include "saved.h"
#include "screens.h"
#include "../../../../source/Ship.h"
#include "../../../../source/System.h"

#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
using Kind = Trail::Kind;

const std::string TWO_THERE = "storage\n\tplanet Kiosk\n\t\tcargo\n\t\t\toutfits\n\t\t\t\tCannon 2\n";

const Outfit *Gun(const std::string &name)
{
	return GameData::Outfits().Get(name);
}

// A pilot who has been in both systems with shops.
struct Buyer : Loaded {
	explicit Buyer(const std::string &more = {}) : Loaded(more)
	{
		for(const char *name : {"Bazaar", "Corner"})
			player.Visit(*GameData::Systems().Get(name));
	}
};

// Every place where it is, as the system and what is said of it.
std::vector<std::string> Told(const PlayerInfo &player, const Wares::Article &article, Kind kind)
{
	const Wares wares(player, article);
	std::vector<std::string> told;
	for(const Trail::Group &group : wares.Places())
		if(group.kind == kind)
			for(const Trail::Place &place : group.places)
				told.push_back(place.system->TrueName() + ": " + wares.About(group, place, Words));
	return told;
}
// #endregion mock data



// #region unit tests
TEST_CASE( "An article is for sale where the player has been, with the shops there", "[layer][wares]" ) {
	World();
	const Wares::Article cannon = {false, Gun("Cannon")};
	CHECK( Told(Loaded().player, cannon, Kind::FOR_SALE).empty() );
	Buyer buyer;
	// Which of two shops has it the map does not tell.
	const std::vector<std::string> both = {"Bazaar: Stall, Booth", "Corner: Kiosk"};
	CHECK( Told(buyer.player, cannon, Kind::FOR_SALE) == both );
	const std::vector<std::string> one = {"Corner: Kiosk"};
	CHECK( Told(buyer.player, {false, Gun("Rifle")}, Kind::FOR_SALE) == one );
	CHECK( Told(buyer.player, {false, Gun("Turret")}, Kind::FOR_SALE).empty() );
}

TEST_CASE( "The ship lands by itself only where there is one such shop", "[layer][wares]" ) {
	World();
	Buyer buyer;
	const Trail::Group sold = Wares(buyer.player, {false, Gun("Cannon")}).Places().front();
	REQUIRE( sold.places.size() == 2 );
	CHECK( !sold.places.front().planet );
	CHECK( sold.places.back().planet == GameData::Planets().Get("Kiosk") );
}

TEST_CASE( "Without an article it is about every shop, and about all that the player keeps", "[layer][wares]" ) {
	World();
	Buyer buyer(TWO_THERE);
	const std::vector<std::string> outfitters = {"Bazaar: Stall, Booth", "Corner: Kiosk"};
	CHECK( Told(buyer.player, {false}, Kind::OUTFITTERS) == outfitters );
	const std::vector<std::string> shipyards = {"Bazaar: Booth"};
	CHECK( Told(buyer.player, {true}, Kind::SHIPYARDS) == shipyards );
	const std::vector<std::string> stored = {"Corner: Kiosk, 2"};
	CHECK( Told(buyer.player, {false}, Kind::STORED) == stored );
	CHECK( Wares(buyer.player, {false}).Name().empty() );
}

TEST_CASE( "What is kept where it is for sale is told as both", "[layer][wares]" ) {
	World();
	Buyer buyer(TWO_THERE);
	const Wares::Article cannon = {false, Gun("Cannon")};
	const std::vector<std::string> stored = {"Corner: Kiosk, 2"};
	CHECK( Told(buyer.player, cannon, Kind::STORED) == stored );
	CHECK( Told(buyer.player, cannon, Kind::FOR_SALE).size() == 2 );
	const System &corner = *GameData::Systems().Get("Corner");
	CHECK( Wares(buyer.player, cannon).IsSold(corner) );
	CHECK( Wares(buyer.player, cannon).IsKept(corner) );
	CHECK( !Wares(buyer.player, cannon).IsKept(*GameData::Systems().Get("Bazaar")) );
	CHECK( Told(buyer.player, {false, Gun("Rifle")}, Kind::STORED).empty() );
}

TEST_CASE( "What is stored where nobody can get it any more is left out", "[layer][wares]" ) {
	World();
	// This one has no outfitter, and that one is gone with its plugin.
	Buyer buyer("storage\n\tplanet Home\n\t\tcargo\n\t\t\toutfits\n\t\t\t\tCannon 2\n"
		"\tplanet Gone\n\t\tcargo\n\t\t\toutfits\n\t\t\t\tCannon 2\n");
	CHECK( Told(buyer.player, {false, Gun("Cannon")}, Kind::STORED).empty() );
	CHECK( !Wares(buyer.player, {false}).IsKept(*GameData::Systems().Get("Here")) );
}

TEST_CASE( "Where a mineral was mined it is not for sale", "[layer][wares]" ) {
	World();
	Buyer buyer("harvested\n\tBazaar Missile\n");
	const Wares::Article missile = {false, Gun("Missile")};
	const std::vector<std::string> mined = {"Bazaar: "};
	CHECK( Told(buyer.player, missile, Kind::MINED) == mined );
	CHECK( Told(buyer.player, missile, Kind::FOR_SALE).empty() );
	CHECK( !Wares(buyer.player, missile).IsSold(*GameData::Systems().Get("Bazaar")) );
}

TEST_CASE( "A parked ship is found by its model", "[layer][wares]" ) {
	World();
	Buyer buyer;
	Ship &ship = *buyer.player.Ships().front();
	ship.SetPlanet(GameData::Planets().Get("Home"));
	const Wares::Article test = {true, nullptr, GameData::Ships().Get("Test")};
	CHECK( Told(buyer.player, test, Kind::PARKED).empty() );
	buyer.player.ParkShip(&ship, true);
	const std::vector<std::string> parked = {"Here: Home, 1"};
	CHECK( Told(buyer.player, test, Kind::PARKED) == parked );
	CHECK( Told(buyer.player, {true}, Kind::PARKED) == parked );
	CHECK( Told(buyer.player, {true, nullptr, GameData::Ships().Get("Wasp")}, Kind::PARKED).empty() );
	// One that waited in space when it was parked.
	ship.SetPlanet(nullptr);
	const std::vector<std::string> inSpace = {"Here: 1"};
	CHECK( Told(buyer.player, test, Kind::PARKED) == inSpace );
}

TEST_CASE( "A planet that lets nobody land says so", "[layer][wares]" ) {
	World();
	Buyer buyer;
	const Government *merchant = GameData::Governments().Get("Merchant");
	const double before = merchant->Reputation();
	merchant->SetReputation(-10.);
	const std::vector<std::string> refused = {"Corner: Kiosk refuses landing"};
	CHECK( Told(buyer.player, {false, Gun("Rifle")}, Kind::FOR_SALE) == refused );
	merchant->SetReputation(before);
}
// #endregion unit tests



} // test namespace
