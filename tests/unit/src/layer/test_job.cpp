/* test_job.cpp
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
#include "../../../../source/layer/Job.h"

// ... and any system includes needed for the test file.
#include "../../../../source/DistanceMap.h"
#include "../../../../source/GameData.h"
#include "../../../../source/Mission.h"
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
// A saved game on the planet, where there is room for 50 tons and a passenger or two.
struct OnPlanet : Loaded {
	explicit OnPlanet(const std::string &more) : Loaded(more), distance(player)
	{
		player.SetPlanet(GameData::Planets().Get("Home"));
		player.Cargo().SetSize(50);
		player.Cargo().SetBunks(2);
	}

	Job Told(const class Mission &mission) const
	{
		return {mission, player, distance, words};
	}

	Job OfOffered() const
	{
		return Told(player.AvailableJobs().front());
	}

	Job OfTaken() const
	{
		return Told(player.Missions().front());
	}


	const Wording::Words words = Words;
	DistanceMap distance;
};

// With what a job to the system "Corner" lies together, on a route past these systems.
std::string AlongRoute(const std::string &stop, const std::vector<const char *> &route)
{
	OnPlanet saved(Offered(stop, "Kiosk"));
	// The plan of the game begins with the end.
	std::vector<const System *> &plan = saved.player.TravelPlan();
	for(const char *system : route)
		plan.insert(plan.begin(), GameData::Systems().Get(system));
	return saved.OfOffered().Along();
}
// #endregion mock data



// #region unit tests
TEST_CASE( "What a job pays and takes along is said in the words of the game", "[layer][job]" ) {
	World();
	const OnPlanet full(Offered("\t\"apparent payment\" 42400\n\tcargo uniforms 32\n\tpassengers 2\n"));
	CHECK( full.OfOffered().Payment() == "42,400 credits" );
	CHECK( full.OfOffered().Load() == "32 tons of uniforms, passengers: 2" );
	const OnPlanet bare(Offered());
	CHECK( bare.OfOffered().Payment().empty() );
	CHECK( bare.OfOffered().Load().empty() );
}

TEST_CASE( "Why a job cannot be taken stands behind its name", "[layer][job]" ) {
	World();
	CHECK( OnPlanet(Offered("\tcargo uniforms 32\n")).OfOffered().Name(true) == "Errand" );
	CHECK( OnPlanet(Offered("\tcargo uniforms 51\n")).OfOffered().Name(true) == "Errand, too little space" );
	CHECK( OnPlanet(Offered("\tpassengers 9\n")).OfOffered().Name(true) == "Errand, too little space" );
	// There is room for it, but something else is missing.
	CHECK( OnPlanet(Offered("\tto accept\n\t\tnever\n")).OfOffered().Name(true) == "Errand, unavailable" );
}

TEST_CASE( "What is still to be done for a mission stands behind its name", "[layer][job]" ) {
	World();
	CHECK( OnPlanet(Mission()).OfTaken().Name(false) == "Parcel" );
	CHECK( OnPlanet(Mission("\twaypoint There\n")).OfTaken().Name(false) == "Parcel, unfinished requirements" );
	CHECK( OnPlanet(Mission("\tfailed\n")).OfTaken().Name(false) == "Parcel, failed" );
	// Then how much time there was does not matter any more.
	CHECK( OnPlanet(Mission("\tfailed\n\tdeadline 10 11 3013\n")).OfTaken().Deadline().empty() );
}

TEST_CASE( "A kind of job that the game only draws in a colour is said", "[layer][job]" ) {
	World();
	const std::string colors = "\tcolor unselected \"illegal job: unselected\"\n\tcargo uniforms 51\n";
	CHECK( OnPlanet(Offered(colors)).OfOffered().Name(true) == "Errand, illegal, too little space" );
}

TEST_CASE( "How much time there is counts for a job on offer as well", "[layer][job]" ) {
	World();
	// The take-off takes one of the days.
	CHECK( OnPlanet(Offered("\tdeadline 20 11 3013\n")).OfOffered().Deadline() == "days left: 4, to spare: 3" );
	CHECK( OnPlanet(Offered("\tdeadline 16 11 3013\n")).OfOffered().Deadline() == "days left: 0, too late" );
	// No way is known to there.
	CHECK( OnPlanet(Offered("\tdeadline 20 11 3013\n", "Kiosk")).OfOffered().Deadline() == "days left: 4" );
	CHECK( OnPlanet(Offered()).OfOffered().Deadline().empty() );
}

TEST_CASE( "Without the setting for it the days to spare are not told", "[layer][job]" ) {
	World();
	Preferences::Set(Preferences::MAP_DEADLINE_BLINK_BY_DISTANCE, false);
	CHECK( OnPlanet(Offered("\tdeadline 20 11 3013\n")).OfOffered().Deadline() == "days left: 4" );
}

TEST_CASE( "With which missions a job lies together is said", "[layer][job]" ) {
	World();
	CHECK( OnPlanet(Offered() + Mission()).OfOffered().Along() == "same system as Parcel" );
	CHECK( OnPlanet(Offered() + Mission("\tfailed\n")).OfOffered().Along().empty() );
	CHECK( OnPlanet(Offered({}, "Kiosk") + Mission()).OfOffered().Along().empty() );
	// A mission is not along with itself.
	CHECK( OnPlanet(Mission()).OfTaken().Along().empty() );
}

TEST_CASE( "A job on the way to where a mission leads is said to be so", "[layer][job]" ) {
	World();
	std::string far = Mission("\twaypoint There\n");
	far.replace(far.find("destination Home"), 16, "destination Kiosk");
	OnPlanet saved(Offered() + far);
	// From there the way to the mission goes past the job.
	for(const char *name : {"There", "Here", "Busy"})
		saved.player.SetSystem(*GameData::Systems().Get(name));
	saved.player.Flagship()->SetSystem(saved.player.GetSystem());
	saved.distance = DistanceMap(saved.player);
	CHECK( saved.OfOffered().Along() == "on the way to Parcel" );
}

TEST_CASE( "A job along the route of the player is said to be so", "[layer][job]" ) {
	World();
	CHECK( AlongRoute("", {"There", "Corner"}) == "on your route" );
	CHECK( AlongRoute("", {"Corner", "There"}) == "on your route" );
	CHECK( AlongRoute("", {"There"}).empty() );
	CHECK( AlongRoute("", {}).empty() );
}

TEST_CASE( "The route has to come past the stops of a job before its end", "[layer][job]" ) {
	World();
	CHECK( AlongRoute("\twaypoint There\n", {"There", "Corner"}) == "on your route" );
	// There the player is already.
	CHECK( AlongRoute("\twaypoint Here\n", {"There", "Corner"}) == "on your route" );
	CHECK( AlongRoute("\twaypoint Busy\n", {"There", "Corner"}).empty() );
	CHECK( AlongRoute("\twaypoint There\n", {"Corner", "There"}).empty() );
}

TEST_CASE( "Jobs along the route stand with those along with a mission", "[layer][job]" ) {
	World();
	std::string other = Offered("\t\"apparent payment\" 9000\n", "Stall");
	other.replace(other.find("name Errand"), 11, "name Better");
	const auto First = [&other](const char *end, const std::string &stop = {}) {
		OnPlanet saved(Offered(stop, "Kiosk") + other);
		saved.player.TravelPlan().push_back(GameData::Systems().Get(end));
		while(saved.player.GetAvailableSortType() != PlayerInfo::CONVENIENT)
			saved.player.NextAvailableSortType();
		if(saved.player.ShouldSortAscending())
			saved.player.ToggleSortAscending();
		return saved.OfOffered().Name(true);
	};
	CHECK( First("There") == "Better" );
	CHECK( First("Corner") == "Errand" );
	// As it is said of them: not where the route does not come past its stops.
	CHECK( First("Corner", "\twaypoint Busy\n") == "Better" );
}

TEST_CASE( "The stops of a mission are those before its end", "[layer][job]" ) {
	World();
	// Where the player has to land is marked as well.
	const OnPlanet saved(Mission("\tstopover Kiosk\n\twaypoint There\n\tmark Far\n\tmark Corner\n"));
	const auto &mission = saved.player.Missions().front();
	const auto stops = Job::Stops(mission);
	REQUIRE( stops.size() == 3 );
	const Job job = saved.OfTaken();
	CHECK( job.Stop(stops.at(0)) == "stop on Kiosk" );
	CHECK( job.Stop(stops.at(1)) == "fly through" );
	CHECK( job.Stop(stops.at(2)) == "marked" );
	CHECK( job.Task(stops.at(1)) == "Parcel, fly through" );
	CHECK( job.Stop({GameData::Systems().Get("Here")}).empty() );
}
// #endregion unit tests



} // test namespace
