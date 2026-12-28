/* test_around.cpp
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
#include "../../../../source/layer/Around.h"

// ... and any system includes needed for the test file.
#include "datanode-factory.h"
#include "pilot.h"
#include "../../../../source/Politics.h"
#include "saved.h"
#include "screens.h"

#include <algorithm>
#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
// What is said of the only ship that flies along, in this system, and whether it has a place there; nothing if there is
// none.
std::string Along(const std::string &government, const std::string &personality, const std::string &category,
	const std::string &system = "Here", const std::string &more = {})
{
	Loaded loaded(Mission(Somebody("accompany", system, government, personality, category) + more));
	loaded.Place();
	const std::vector<Thing> things = Around::Look(loaded.engine, loaded.player, Words);
	const auto it = std::ranges::find(things, Thing::Kind::OWN, &Thing::kind);
	return it == things.end() ? std::string() : it->text + (it->hasDistance ? ", here" : ", elsewhere");
}

// What is said of the planet here after this change to it, and if it pays the player tribute.
std::string Home(const std::string &change, bool isDominated = false)
{
	Loaded loaded;
	GameData::Change(AsDataNode("planet Home\n\t" + change), loaded.player);
	GameData::GetPolitics().DominatePlanet(GameData::Planets().Get("Home"), isDominated);
	const std::vector<Thing> things = Around::Look(loaded.engine, loaded.player, Words);
	const auto it = std::ranges::find(things, Thing::Kind::PLANET, &Thing::kind);
	return it == things.end() ? std::string() : it->text;
}
// #endregion mock data



// #region unit tests
TEST_CASE( "Who flies along for a mission is told wherever that is", "[layer][around]" ) {
	World();
	CHECK( Along("Merchant", "escort", "Transport").starts_with("Abaddon, Raider, Merchant") );
	CHECK( Along("Merchant", "escort", "Transport").ends_with(", here") );
	CHECK( Along("Merchant", "escort", "Transport", "There").find(", in unexplored system, ") != std::string::npos );
	CHECK( Along("Merchant", "escort", "Transport", "There").ends_with(", elsewhere") );
	// The game counts all of the government of the player as well.
	CHECK( Along("Escort", "timid", "Transport", "There").ends_with(", elsewhere") );
	CHECK( Along("Merchant", "timid", "Transport").empty() );
}

TEST_CASE( "A fighter of a mission has no place in the list of the fleet", "[layer][around]" ) {
	World();
	CHECK( Along("Merchant", "escort", "Fighter") == "Abaddon, Raider, Merchant, here" );
	CHECK( Along("Merchant", "escort", "Fighter", "There").empty() );
}

TEST_CASE( "What is seen of a ship is told of every ship that is no wreck", "[layer][around]" ) {
	World();
	Loaded loaded(Mission(Somebody("accompany", "Here", "Merchant", "timid", "Transport")));
	loaded.Place();
	const auto Other = [&loaded] {
		const std::vector<Thing> things = Around::Look(loaded.engine, loaded.player, Words);
		const auto it = std::ranges::find(things, Thing::Kind::OTHER, &Thing::kind);
		return it == things.end() ? std::string() : it->text;
	};
	REQUIRE( Other() == "Abaddon, Raider, Merchant" );
	Ship &ship = *loaded.engine.Ships().back();
	ship.TakeDamage(DamageProfile(ship, *GameData::Outfits().Get("Turret")->GetWeapon(), 1.).CalculateDamage(), nullptr);
	CHECK( Other() == "Abaddon, Raider, Merchant, ionized" );
}

TEST_CASE( "A planet tells whose it is if not of who has the system, and what it thinks of you", "[layer][around]" ) {
	World();
	CHECK( Home("government Merchant") == "Home, planet, Merchant" );
	CHECK( Home("government Pirate") == "Home, planet, Pirate, landing refused, hostile" );
	CHECK( Home("government Republic") == "Home, planet" );
	CHECK( Home("\"required reputation\" 5") == "Home, planet, landing refused" );
	CHECK( Home("\"required reputation\" 0", true) == "Home, planet, dominated" );
	CHECK( Home("\"required reputation\" 0") == "Home, planet" );
}
// #endregion unit tests



} // test namespace
