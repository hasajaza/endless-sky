/* test_lookout.cpp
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
#include "../../../../source/layer/Lookout.h"

// ... and any system includes needed for the test file.
#include "screens.h"

#include <array>
#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
// Things are told apart by where they are kept.
const std::array<char, 6> PLACES{};

Thing Planet(int number, const std::string &name, double x, double y)
{
	return {&PLACES.at(number), Thing::Kind::PLANET, name, x, y, 10.};
}

Thing Enemy(int number, const std::string &name, double x, double y)
{
	return {&PLACES.at(number), Thing::Kind::ENEMY, name, x, y, 10.};
}

// Two planets, the far one first, and an enemy.
std::vector<Thing> System()
{
	return {Planet(0, "Earth", 0., 1234.), Planet(1, "Luna", 670., -670.), Enemy(2, "Scrapper", -95., 0.)};
}
// #endregion mock data



// #region unit tests
TEST_CASE( "The arrows go through the things of one kind, nearest first, to silent ends", "[layer][lookout]" ) {
	Lookout lookout;
	const std::vector<Thing> now = System();
	CHECK( lookout.Go(now, true, Words) == "Planets, 2. Luna, 940 north-east" );
	CHECK( lookout.Go(now, true, Words) == "Earth, 1200 south" );
	CHECK( lookout.Go(now, true, Words).empty() );
	CHECK( lookout.Go(now, false, Words) == "Luna, 940 north-east" );
	CHECK( lookout.Go(now, false, Words).empty() );
}

TEST_CASE( "Of the kinds only those are there of which there is something", "[layer][lookout]" ) {
	Lookout lookout;
	const std::vector<Thing> now = System();
	lookout.Go(now, true, Words);
	CHECK( lookout.Turn(now, true, Words) == "Enemies, 1. Scrapper, 95 west" );
	CHECK( lookout.Turn(now, true, Words).empty() );
	CHECK( lookout.Go(now, true, Words).empty() );
	CHECK( lookout.Turn(now, false, Words) == "Planets, 2. Luna, 940 north-east" );
	CHECK( lookout.Turn(now, false, Words).empty() );
	CHECK( Lookout().Go({}, true, Words).empty() );
	// In a system without the kind where she was before.
	CHECK( Lookout().Go({now.back()}, true, Words) == "Enemies, 1. Scrapper, 95 west" );
}

TEST_CASE( "When the last thing of a kind is gone the arrows go on to another kind", "[layer][lookout]" ) {
	Lookout lookout;
	std::vector<Thing> now = System();
	lookout.Go(now, true, Words);
	lookout.Turn(now, true, Words);
	now.pop_back();
	CHECK( lookout.Go(now, true, Words) == "Planets, 2. Luna, 940 north-east" );
	CHECK( lookout.Go(now, true, Words) == "Earth, 1200 south" );
	CHECK( lookout.Go({}, false, Words).empty() );
}

TEST_CASE( "No thing changes its place as long as the player stays in its kind", "[layer][lookout]" ) {
	Lookout lookout;
	std::vector<Thing> now = System();
	lookout.Go(now, true, Words);
	// The far one is nearest now, and another one has come even nearer.
	now[0].y = 50.;
	now.push_back(Planet(3, "Mars", 20., 0.));
	CHECK( lookout.Go(now, true, Words) == "Earth, 50 south" );
	CHECK( lookout.Go(now, true, Words) == "Mars, 20 east" );
	CHECK( lookout.Go(now, false, Words) == "Earth, 50 south" );
	// What is gone is skipped, also if she was there.
	now.erase(now.begin());
	CHECK( lookout.Go(now, false, Words) == "Luna, 940 north-east" );
	CHECK( lookout.Go(now, true, Words) == "Mars, 20 east" );
	now.pop_back();
	CHECK( lookout.Go(now, true, Words).empty() );
	// Anew after another screen, in the kind where she was.
	lookout.Open();
	now.push_back(Planet(3, "Mars", 20., 0.));
	CHECK( lookout.Go(now, true, Words) == "Planets, 2. Mars, 20 east" );
}

TEST_CASE( "What is in another system comes after what is here", "[layer][lookout]" ) {
	Lookout lookout;
	const std::vector<Thing> now = {{PLACES.data(), Thing::Kind::OWN, "Wing", 9., 0., 0., false},
		{&PLACES[1], Thing::Kind::OWN, "Scout", 0., 500.}};
	CHECK( lookout.Go(now, true, Words) == "Your ships, 2. Scout, 500 south" );
	CHECK( lookout.Go(now, true, Words) == "Wing, east" );
}

TEST_CASE( "An enemy that is disabled goes to another kind", "[layer][lookout]" ) {
	Lookout lookout;
	std::vector<Thing> now = {Enemy(0, "Scrapper", 0., 95.), Enemy(1, "Barb", 0., 300.)};
	lookout.Go(now, true, Words);
	now.front().kind = Thing::Kind::WRECK;
	// For Enter it is still the one that was said last: now it can be boarded.
	REQUIRE( lookout.At(now) );
	CHECK( lookout.At(now)->text == "Scrapper" );
	CHECK( lookout.Follow(now, PLACES.data(), Words) == "Scrapper, disabled, 95 south" );
	lookout.Follow(now, &PLACES[1], Words);
	CHECK( lookout.Go(now, false, Words).empty() );
	CHECK( lookout.Turn(now, true, Words) == "Wrecks, 1. Scrapper, 95 south" );
}

TEST_CASE( "What the game chooses is said, and the arrows go on from there", "[layer][lookout]" ) {
	Lookout lookout;
	const std::vector<Thing> now = System();
	lookout.Go(now, true, Words);
	CHECK( lookout.Follow(now, &PLACES[2], Words) == "Scrapper, enemy, 95 west" );
	CHECK( lookout.Turn(now, false, Words) == "Planets, 2. Luna, 940 north-east" );
	CHECK( lookout.Follow(now, PLACES.data(), Words) == "Earth, 1200 south" );
	CHECK( lookout.Go(now, false, Words) == "Luna, 940 north-east" );
	// She may not know of this one.
	CHECK( lookout.Follow(now, &PLACES[5], Words).empty() );
	// At once in another system.
	lookout.Open();
	CHECK( lookout.Follow(now, &PLACES[1], Words) == "Luna, 940 north-east" );
	CHECK( lookout.Go(now, true, Words) == "Earth, 1200 south" );
}

TEST_CASE( "What is chosen without a key is said, and changes nothing of where she is", "[layer][lookout]" ) {
	Lookout lookout;
	const std::vector<Thing> now = System();
	CHECK( Lookout::Tell(now, &PLACES[2], Words) == "Scrapper, enemy, 95 west" );
	CHECK( !lookout.At(now) );
	lookout.Go(now, true, Words);
	CHECK( Lookout::Tell(now, &PLACES[2], Words) == "Scrapper, enemy, 95 west" );
	REQUIRE( lookout.At(now) );
	CHECK( lookout.At(now)->text == "Luna" );
	CHECK( lookout.Go(now, true, Words) == "Earth, 1200 south" );
	CHECK( Lookout::Tell(now, &PLACES[5], Words).empty() );
}

TEST_CASE( "Enter is for what was said last, as long as it is there", "[layer][lookout]" ) {
	Lookout lookout;
	std::vector<Thing> now = System();
	CHECK( !lookout.At(now) );
	lookout.Go(now, true, Words);
	REQUIRE( lookout.At(now) );
	CHECK( lookout.At(now)->text == "Luna" );
	lookout.Open();
	CHECK( !lookout.At(now) );
	lookout.Go(now, true, Words);
	now.erase(now.begin() + 1);
	CHECK( !lookout.At(now) );
}

TEST_CASE( "A place is a distance and a direction, or only the last, or here", "[layer][lookout]" ) {
	const auto Said = [](double x, double y, bool hasDistance) {
		return Lookout().Go({{PLACES.data(), Thing::Kind::EXIT, "Sol", x, y, 10., hasDistance}}, true, Words);
	};
	CHECK( Said(0., -99., true) == "Exits, 1. Sol, 99 north" );
	CHECK( Said(-7., -7., true) == "Exits, 1. Sol, here" );
	CHECK( Said(-100., 100., true) == "Exits, 1. Sol, 140 south-west" );
	CHECK( Said(12345., 100., true) == "Exits, 1. Sol, 12000 east" );
	CHECK( Said(-3., -3., false) == "Exits, 1. Sol, north-west" );
	CHECK( Said(100., 90., false) == "Exits, 1. Sol, south-east" );
}
// #endregion unit tests



} // test namespace
