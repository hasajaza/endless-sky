/* test_alarm.cpp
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
#include "../../../../source/layer/Alarm.h"

// ... and any system includes needed for the test file.
#include "screens.h"

#include <array>
#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
using Texts = std::vector<std::string>;
using Signs = std::vector<Alarm::Sign>;

constexpr int PATIENCE = 5;
constexpr int PAUSE = 3;

const Signs BURNING = {{"burning", nullptr, "Your ship is burning."}};

// What is said in this many frames in which this is to be seen.
Texts Seen(Alarm &alarm, const Signs &signs, int frames = 1, bool isStill = false)
{
	Texts said;
	for(int i = 0; i < frames; ++i)
		for(const std::string &text : alarm.Step(signs, isStill, PATIENCE, PAUSE, Words))
			said.push_back(text);
	return said;
}

Alarm::Sign Attacker(const int &ship, const std::string &name)
{
	return {"attacks", &ship, name, {}, true};
}
// #endregion mock data



// #region unit tests
TEST_CASE( "What is seen is said when it begins, however long it goes on", "[layer][alarm]" ) {
	Alarm alarm;
	CHECK( Seen(alarm, BURNING, 100) == Texts{"Your ship is burning."} );
}

TEST_CASE( "It is new again only after it was gone for a while", "[layer][alarm]" ) {
	Alarm alarm;
	Seen(alarm, BURNING);
	CHECK( Seen(alarm, {}, PATIENCE - 1).empty() );
	CHECK( Seen(alarm, BURNING).empty() );
	CHECK( Seen(alarm, {}, PATIENCE).empty() );
	CHECK( Seen(alarm, BURNING).size() == 1 );
}

TEST_CASE( "What is urgent is said again as long as it is there", "[layer][alarm]" ) {
	Alarm alarm;
	Signs nuclear = {{"nuclear", nullptr, "Nuclear missiles, 1, 800 north"}};
	nuclear.front().isUrgent = true;
	CHECK( Seen(alarm, nuclear, PATIENCE).size() == 1 );
	nuclear.front().text = "Nuclear missiles, 1, 300 north";
	CHECK( Seen(alarm, nuclear, PATIENCE) == Texts{"Nuclear missiles, 1, 300 north"} );
}

TEST_CASE( "What has words for its end says them at once, and is new at once", "[layer][alarm]" ) {
	Alarm alarm;
	const Signs disabled = {{"disabled", nullptr, "Your ship is disabled.", "Your ship is no longer disabled."}};
	CHECK( Seen(alarm, disabled, 2) == Texts{"Your ship is disabled."} );
	CHECK( Seen(alarm, {}, 100) == Texts{"Your ship is no longer disabled."} );
	CHECK( Seen(alarm, disabled) == Texts{"Your ship is disabled."} );
}

TEST_CASE( "Two signs that begin together and say the same are said once", "[layer][alarm]" ) {
	Alarm alarm;
	const Signs hit = {{"hit", nullptr, "Hit, shields 9%."}, {"half", nullptr, "Hit, shields 9%."}};
	CHECK( Seen(alarm, hit) == Texts{"Hit, shields 9%."} );
	// But not if one only stands in the other.
	const Signs roses = {{"first", nullptr, "Black Rose is disabled."}, {"second", nullptr, "Rose is disabled."}};
	CHECK( Seen(alarm, roses).size() == 2 );
}

TEST_CASE( "In a pause nothing gets older, but what is new is said", "[layer][alarm]" ) {
	Alarm alarm;
	Signs nuclear = {{"nuclear", nullptr, "Nuclear missiles, 1, 800 north"}};
	nuclear.front().isUrgent = true;
	CHECK( Seen(alarm, nuclear, 100, true).size() == 1 );
	Seen(alarm, BURNING, 1, true);
	CHECK( Seen(alarm, {}, 100, true).empty() );
	CHECK( Seen(alarm, BURNING, 1, true).empty() );
}

TEST_CASE( "Attackers that come shortly after another are said together", "[layer][alarm]" ) {
	Alarm alarm;
	const std::array<int, 3> ships = {};
	const Alarm::Sign first = Attacker(ships[0], "Quicksilver, 700 north");
	const Alarm::Sign second = Attacker(ships[1], "Rusty, 500 east");
	const Alarm::Sign third = Attacker(ships[2], "Fury, 900 south");
	CHECK( Seen(alarm, {first}) == Texts{"Attacked by Quicksilver, 700 north."} );
	CHECK( Seen(alarm, {second, first}).empty() );
	CHECK( Seen(alarm, {second, first, third}).empty() );
	// Who has let go by then is left out, and the nearest of the others is named.
	CHECK( Seen(alarm, {second, first, third}, 100) == Texts{"Attacked by 2 ships, the nearest Rusty, 500 east."} );
}
// #endregion unit tests



} // test namespace
