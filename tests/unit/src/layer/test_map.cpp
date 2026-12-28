/* test_map.cpp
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
#include "../../../../source/layer/Map.h"

// ... and any system includes needed for the test file.
#include "../../../../source/DistanceMap.h"
#include "../../../../source/GameData.h"
#include "../../../../source/Mission.h"
#include "pilot.h"
#include "../../../../source/Planet.h"
#include "../../../../source/PlayerInfo.h"
#include "saved.h"
#include "screens.h"
#include "../../../../source/System.h"

#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
using Kind = Trail::Kind;

const System *Named(const std::string &name)
{
	return GameData::Systems().Get(name);
}

// Where a job or a mission stands on the job board.
Trail::Place Of(const class Mission &mission)
{
	return {mission.Destination()->GetSystem(), mission.Destination(), &mission};
}

// The map of a saved game, that says each place as the player comes there.
struct Opened : Loaded {
	explicit Opened(const std::string &more = {}, const System *special = nullptr)
		: Loaded(more), distance(player), map(player, distance, special, words)
	{
		// Then the player has seen what lies next to it.
		player.Visit(*player.GetSystem());
		Again();
	}

	// What has been seen since then is there as well.
	void Again()
	{
		distance = DistanceMap(player);
		// So does every map when it opens.
		player.CacheMissionInformation(true);
		trail.Open(map.Places());
	}

	std::string Here() const
	{
		return Wording::Sentences({map.Title(trail), Wording::Together({map.Name(trail), map.About(trail)})});
	}

	std::string Next()
	{
		trail.Go(true);
		return Here();
	}

	std::string Into()
	{
		trail.Into(map.Inside(trail));
		return Here();
	}


	const Wording::Words words = Words;
	DistanceMap distance;
	Map map;
	Trail trail;
};
// #endregion mock data



// #region unit tests
TEST_CASE( "The map begins with the missions, and then says every system it draws", "[layer][map]" ) {
	World();
	Opened opened(Mission("\twaypoint There\n"));
	CHECK( opened.Here() == "Missions. Here, you are here, Parcel, Home, unfinished requirements" );
	CHECK( opened.Next() == "Missions. unexplored system, 1 jump, north, Parcel, fly through" );
	CHECK( opened.Next() == "Systems. Here, you are here, Parcel, Home, unfinished requirements" );
	CHECK( opened.Next() == "Systems. unexplored system, 1 jump, north, Parcel, fly through" );
}

TEST_CASE( "A place without a mission is its name, the jumps and the direction", "[layer][map]" ) {
	World();
	Opened opened;
	CHECK( opened.Here() == "Systems. Here, you are here" );
	// The player has seen it from here, and does not know its name.
	CHECK( opened.Next() == "Systems. unexplored system, 1 jump, north" );
	opened.player.Visit(*Named("Far"));
	opened.Again();
	opened.Next();
	// That one is only seen as well, and no way goes there.
	CHECK( opened.Next() == "Systems. unexplored system, no known route, south" );
	CHECK( opened.Next() == "Systems. Far, no known route, south" );
}

TEST_CASE( "What a mission asks is said, and how much time there is for it", "[layer][map]" ) {
	World();
	const std::string here = "Missions. Here, you are here, Parcel, Home, ";
	CHECK( Opened(Mission("\tdeadline 20 11 3013\n")).Here() == here + "days left: 4, to spare: 4" );
	CHECK( Opened(Mission("\tstopover Home\n")).Here() == here + "unfinished requirements" );
	Opened marked(Mission("\tmark There\n"));
	CHECK( marked.Next() == "Missions. unexplored system, 1 jump, north, Parcel, marked" );
	// It leads nowhere any more.
	CHECK( Opened(Mission("\tfailed\n")).Here() == "Systems. Here, you are here" );
}

TEST_CASE( "Inside a system are its missions, its planets and its exits", "[layer][map]" ) {
	World();
	std::string second = Mission();
	second.replace(second.find("8fdba276"), 8, "8fdba277");
	Opened opened(Mission() + second);
	CHECK( opened.Here() == "Missions. Here, you are here, missions: 2" );
	CHECK( opened.Into() == "Missions in Here. Parcel, Home" );
	// Nothing is inside a mission.
	CHECK( opened.Into() == "Missions in Here. Parcel, Home" );
	opened.Next();
	CHECK( opened.Next() == "Planets in Here. Home, friendly, not yet visited" );
	CHECK( opened.Next() == "Exits in Here. unexplored system, north" );
	CHECK( opened.Into() == "Exits in unexplored system. Here, south, missions: 2" );
}

TEST_CASE( "With a jump drive the exits are also those within its range, clockwise from the north", "[layer][map]" ) {
	World();
	Opened opened;
	opened.player.Flagship()->AddOutfit(GameData::Outfits().Get("Jump Drive"), 1);
	opened.player.Visit(*Named("Busy"));
	opened.Again();
	opened.Into();
	std::vector<std::string> exits;
	for(std::string here = opened.Next(), before; here != before; here = opened.Next())
		exits.push_back(before = here);
	const std::vector<std::string> expected = {"Exits in Here. unexplored system, north",
		"Exits in Here. Busy, south, jump drive"};
	CHECK( exits == expected );
}

TEST_CASE( "Where a wormhole leads is told once the player has been through it", "[layer][map]" ) {
	World();
	Opened opened;
	const System &rim = *Named("Rim");
	opened.player.SetSystem(rim);
	opened.player.Flagship()->SetSystem(&rim);
	opened.player.Visit(rim);
	opened.Again();
	CHECK( opened.Into() == "Exits in Rim. ???, wormhole" );
	CHECK( opened.trail.IsAtUnknown() );
	opened.player.Visit(*GameData::Planets().Get("Gate"));
	opened.player.Visit(*Named("Core"));
	opened.Again();
	CHECK( opened.Into() == "Exits in Rim. ???, wormhole, to Core" );
	CHECK_FALSE( opened.trail.IsAtUnknown() );
	CHECK( opened.Into() == "Exits in Core. ???, wormhole, to Rim" );
}

TEST_CASE( "Of a government the map tells its systems", "[layer][map]" ) {
	World();
	Opened opened;
	for(const char *name : {"Bazaar", "Corner"})
		opened.player.Visit(*Named(name));
	opened.Again();
	while(opened.trail.Here().kind != Kind::GOVERNMENTS)
		opened.trail.Turn(true);
	CHECK( opened.Here() == "Governments. Republic" );
	CHECK( opened.Into() == "Systems in Republic. Here, you are here" );
	CHECK( opened.Next() == "Systems in Republic. Bazaar, no known route, east" );
	opened.trail.Out();
	CHECK( opened.Next() == "Governments. Merchant" );
}

TEST_CASE( "Nothing is said that the map does not draw", "[layer][map]" ) {
	World();
	// It lies too far away to be seen.
	const System *far = Named("Far");
	Opened opened;
	for(const Trail::Group &group : opened.map.Places())
		for(const Trail::Place &place : group.places)
			CHECK( place.system != far );
	// But the one that the map was opened for it does draw.
	Opened offered({}, far);
	offered.trail.To(far, Kind::MISSIONS);
	CHECK( offered.Here() == "Systems. unexplored system, no known route, south, a mission on offer" );
}

TEST_CASE( "To where no way is known the map first leads to where the player has not been", "[layer][map]" ) {
	World();
	Opened opened;
	// The system where the player is lies nearer to that one, but there is nothing more to find.
	CHECK( opened.map.Towards(*Named("Far")) == Named("There") );
	opened.player.Visit(*Named("There"));
	opened.Again();
	CHECK_FALSE( opened.map.Towards(*Named("Far")) );
}

TEST_CASE( "On the job board a job is its name, its payment, the jumps and the time", "[layer][map]" ) {
	World();
	Opened opened(Mission("\t\"apparent payment\" 42400\n\twaypoint There\n\tdeadline 20 11 3013\n")
		+ Offered("\t\"apparent payment\" 9000\n", "Kiosk"));
	opened.trail.Open({{Kind::OFFERED, {Of(opened.player.AvailableJobs().front())}},
		{Kind::TAKEN, {Of(opened.player.Missions().front())}}});
	// Where no way is known the direction tells where it is.
	CHECK( opened.Here() == "Jobs. Errand, 9,000 credits, no known route, east" );
	const std::string mission = "Your jobs. Parcel, unfinished requirements, ";
	CHECK( opened.Next() == mission + "42,400 credits, you are here, days left: 4, to spare: 2" );
	CHECK( opened.map.Far(*Named("There")) == "1 jump, north" );
	// Behind it stands first where the player has to stop, and then the system that it leads to.
	CHECK( opened.Into() == "Stops. unexplored system, 1 jump, north, fly through" );
	CHECK( opened.Next() == "Planets in Here. Home, friendly, not yet visited" );
	CHECK( opened.Next() == "Exits in Here. unexplored system, north, Parcel, fly through" );
}

TEST_CASE( "The ship lands at the end of a job on offer too if nothing else is asked", "[layer][map]" ) {
	World();
	for(const bool isAll : {true, false})
	{
		Opened opened(Offered(isAll ? "" : "\twaypoint There\n", "Kiosk"));
		opened.trail.Open({{Kind::OFFERED, {Of(opened.player.AvailableJobs().front())}}});
		CHECK( opened.map.Landing(opened.trail) == (isAll ? GameData::Planets().Get("Kiosk") : nullptr) );
	}
}

TEST_CASE( "A job that lacks something else than room is unavailable on the map as well", "[layer][map]" ) {
	World();
	Opened opened(Offered("\tto accept\n\t\tnever\n"));
	opened.trail.To(Named("Here"), Kind::JOBS);
	CHECK( opened.Here() == "Where jobs lead. Here, you are here, Errand, unavailable" );
}

TEST_CASE( "The ship lands where nothing but that is left of a mission", "[layer][map]" ) {
	World();
	const Planet *home = GameData::Planets().Get("Home");
	Opened opened(Mission());
	CHECK( opened.map.Landing(opened.trail) == home );
	Opened unfinished(Mission("\twaypoint There\n"));
	CHECK( !unfinished.map.Landing(unfinished.trail) );
	unfinished.trail.Turn(true);
	CHECK( !unfinished.map.Landing(unfinished.trail) );
	// Of two missions there, only the one that is finished.
	std::string second = Mission("\twaypoint There\n");
	second.replace(second.find("8fdba276"), 8, "8fdba277");
	Opened both(Mission() + second);
	both.Into();
	CHECK( both.map.Landing(both.trail) == home );
	both.Next();
	CHECK( !both.map.Landing(both.trail) );
}

TEST_CASE( "Without a ship there is no route, and the places are said all the same", "[layer][map]" ) {
	World();
	Opened opened;
	opened.player.Visit(*Named("There"));
	opened.player.TravelPlan() = {Named("There")};
	opened.Again();
	CHECK( opened.Here() == "Route. There, jump 1, north" );
	opened.player.ParkShip(opened.player.Ships().front().get(), true);
	CHECK( !opened.player.Flagship() );
	opened.Again();
	CHECK( opened.Here() == "Systems. Here, you are here" );
}
// #endregion unit tests



} // test namespace
