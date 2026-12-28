/* test_trail.cpp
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
#include "../../../../source/layer/Trail.h"

// ... and any system includes needed for the test file.
#include "../../../../source/Mission.h"
#include "../../../../source/Planet.h"
#include "../../../../source/System.h"

#include <array>
#include <cstddef>
#include <vector>

namespace { // test namespace

// #region mock data
using Kind = Trail::Kind;

// The trail only tells them apart.
const std::array<System, 5> SYSTEMS{};
const Planet PLANET{};

std::vector<Trail::Place> Places(std::size_t from, std::size_t to)
{
	std::vector<Trail::Place> places;
	for(std::size_t i = from; i < to; ++i)
		places.push_back({&SYSTEMS.at(i)});
	return places;
}

// No route, so that group is passed over.
std::vector<Trail::Group> Groups()
{
	return {{Kind::MISSIONS, Places(3, 5)}, {Kind::ROUTE, {}}, {Kind::SYSTEMS, Places(0, 5)}};
}

Trail Opened()
{
	Trail trail;
	trail.Open(Groups());
	return trail;
}

// Which system the player is at, and in which kind of group.
void CheckAt(const Trail &trail, Kind kind, std::size_t number)
{
	CHECK( trail.Here().kind == kind );
	CHECK( trail.At().system == &SYSTEMS.at(number) );
}
// #endregion mock data



// #region unit tests
TEST_CASE( "The arrows go through the groups of the map, and stay at the ends", "[layer][trail]" ) {
	Trail trail = Opened();
	CheckAt(trail, Kind::MISSIONS, 3);
	trail.Go(false);
	CheckAt(trail, Kind::MISSIONS, 3);
	trail.Go(true);
	CheckAt(trail, Kind::MISSIONS, 4);
	CHECK( trail.Number() == 1 );
	trail.Go(true);
	CheckAt(trail, Kind::SYSTEMS, 0);
	trail.Go(false);
	CheckAt(trail, Kind::MISSIONS, 4);
	for(int i = 0; i < 9; ++i)
		trail.Go(true);
	CheckAt(trail, Kind::SYSTEMS, 4);
}

TEST_CASE( "From group to group the player comes to the first place", "[layer][trail]" ) {
	Trail trail = Opened();
	trail.Go(true);
	trail.Turn(true);
	CheckAt(trail, Kind::SYSTEMS, 0);
	trail.Go(true);
	trail.Turn(true);
	CheckAt(trail, Kind::SYSTEMS, 1);
	trail.Turn(false);
	CheckAt(trail, Kind::MISSIONS, 3);
	trail.Turn(false);
	CheckAt(trail, Kind::MISSIONS, 3);
}

TEST_CASE( "Left leads back the way the player came, one system at a time", "[layer][trail]" ) {
	Trail trail = Opened();
	CHECK( !trail.Inside() );
	trail.Go(true);
	trail.Into({{Kind::PLANETS, {}}, {Kind::EXITS, Places(1, 3)}});
	CheckAt(trail, Kind::EXITS, 1);
	CHECK( trail.Inside()->system == &SYSTEMS[4] );
	trail.Go(true);
	trail.Into({{Kind::EXITS, Places(0, 1)}});
	CHECK( trail.Inside()->system == &SYSTEMS[2] );
	// There is nothing inside.
	trail.Into({{Kind::EXITS, {}}});
	CheckAt(trail, Kind::EXITS, 0);
	trail.Out();
	CheckAt(trail, Kind::EXITS, 2);
	trail.Out();
	CheckAt(trail, Kind::MISSIONS, 4);
	trail.Out();
	CheckAt(trail, Kind::MISSIONS, 4);
}

TEST_CASE( "A new route leaves the player where she is, also inside a system", "[layer][trail]" ) {
	Trail trail = Opened();
	trail.Turn(true);
	trail.Go(true);
	trail.Into({{Kind::EXITS, Places(2, 4)}});
	std::vector<Trail::Group> groups = Groups();
	groups[1].places = Places(1, 3);
	trail.Renew(groups);
	CheckAt(trail, Kind::EXITS, 2);
	trail.Out();
	CheckAt(trail, Kind::SYSTEMS, 1);
	trail.Turn(false);
	CheckAt(trail, Kind::ROUTE, 1);
	// It is gone with its group.
	trail.Renew(Groups());
	CheckAt(trail, Kind::SYSTEMS, 1);
}

TEST_CASE( "A new route leaves the player inside the same system, also if that is no longer on it", "[layer][trail]" ) {
	Trail trail;
	std::vector<Trail::Group> groups = Groups();
	groups[1].places = Places(1, 3);
	trail.Open(groups);
	trail.Turn(true);
	trail.Go(true);
	CheckAt(trail, Kind::ROUTE, 2);
	trail.Into({{Kind::EXITS, Places(3, 5)}});
	groups[1].places = Places(4, 5);
	trail.Renew(groups);
	CheckAt(trail, Kind::EXITS, 3);
	CHECK( trail.Inside()->system == &SYSTEMS[2] );
	trail.Out();
	CheckAt(trail, Kind::SYSTEMS, 2);
}

TEST_CASE( "Of a route that passes a system twice the last time counts", "[layer][trail]" ) {
	Trail trail;
	trail.Open({{Kind::ROUTE, {{&SYSTEMS[1]}, {&SYSTEMS[2]}, {&SYSTEMS[1]}}}, {Kind::SYSTEMS, Places(0, 5)}});
	trail.To(&SYSTEMS[1], Kind::ROUTE);
	CheckAt(trail, Kind::ROUTE, 1);
	CHECK( trail.Number() == 2 );
}

TEST_CASE( "The game leads to a system from a group on, and to a planet inside it", "[layer][trail]" ) {
	Trail trail = Opened();
	trail.To(&SYSTEMS[4], Kind::MISSIONS);
	CheckAt(trail, Kind::MISSIONS, 4);
	trail.Into({{Kind::PLANETS, {{&SYSTEMS[4]}, {&SYSTEMS[4], &PLANET}}}, {Kind::EXITS, Places(0, 2)}});
	trail.To(&PLANET);
	CHECK( trail.At().planet == &PLANET );
	CHECK( trail.Number() == 1 );
	// One that is not there leaves the player at its system.
	const Planet other{};
	trail.To(&other);
	CheckAt(trail, Kind::MISSIONS, 4);
	CHECK( !trail.Inside() );
	trail.To(&SYSTEMS[4], Kind::ROUTE);
	CheckAt(trail, Kind::SYSTEMS, 4);
	CHECK( !trail.Inside() );
}

TEST_CASE( "The trail goes to a mission wherever it stands, and knows that it has nothing", "[layer][trail]" ) {
	const std::array<Mission, 3> missions{};
	const auto Of = [&missions](std::size_t number) -> Trail::Place {
		return {&SYSTEMS.at(0), nullptr, &missions.at(number)}; };
	Trail trail;
	trail.Open({{Kind::OFFERED, {Of(0), Of(1)}}, {Kind::TAKEN, {Of(2)}}});
	CHECK_FALSE( trail.IsEmpty() );
	trail.To(&missions.at(2));
	CHECK( trail.Here().kind == Kind::TAKEN );
	trail.Into({{Kind::EXITS, Places(1, 2)}});
	trail.To(&missions.at(1));
	CHECK_FALSE( trail.Inside() );
	CHECK( trail.Here().kind == Kind::OFFERED );
	CHECK( trail.Number() == 1 );
	trail.Open({{Kind::OFFERED, {}}, {Kind::TAKEN, {}}});
	CHECK( trail.IsEmpty() );
}
// #endregion unit tests



} // test namespace
