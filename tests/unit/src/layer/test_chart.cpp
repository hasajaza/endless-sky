/* test_chart.cpp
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
#include "../../../../source/layer/Chart.h"

// ... and any system includes needed for the test file.
#include "../../../../source/AI.h"
#include "../../../../source/Command.h"
#include "../../../../source/Engine.h"
#include "../../../../source/Flotsam.h"
#include "../../../../source/GameData.h"
#include "../../../../source/layer/Layer.h"
#include "../../../../source/MapDetailPanel.h"
#include "pilot.h"
#include "../../../../source/Planet.h"
#include "../../../../source/PlayerInfo.h"
#include "saved.h"
#include "screens.h"
#include "../../../../source/Ship.h"
#include "../../../../source/System.h"
#include "../../../../source/Visual.h"
#include "../../../../source/layer/Wording.h"

#include <algorithm>
#include <list>
#include <memory>
#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
// It lets a test press its keys.
class Shown : public MapDetailPanel {
public:
	using MapDetailPanel::KeyDown;
	using MapDetailPanel::MapDetailPanel;
};

// The map of the game, opened in a saved game.
struct Opened {
	explicit Opened(PlayerInfo &player)
		: panel(player), chart(Layer::Get().chart) {}

	std::string Row() const { return chart.Tell({}, Words).row; }

	std::string Pressed(SDL_Keycode key)
	{
		chart.Press(key, KMOD_NONE, {}, Words);
		return Row();
	}

	// The value of the place with this name, or nothing.
	std::string Value(const std::string &name) const
	{
		const Read now = chart.Tell({}, Words);
		const auto it = std::ranges::find(now.values, name, &Read::Value::name);
		return it == now.values.end() ? std::string() : it->text;
	}


	Shown panel;
	Chart &chart;
};
// The ship flies until it begins its jump to the next system.
void Depart(Loaded &pilot)
{
	Ship &flagship = *pilot.player.Flagship();
	AI &ai = pilot.engine.GetAI();
	Command jump = Command::JUMP;
	std::vector<Visual> visuals;
	std::list<std::shared_ptr<Flotsam>> flotsam;
	constexpr int MINUTE = 3600;
	for(int frame = 0; frame < MINUTE && !flagship.IsEnteringHyperspace(); ++frame)
	{
		ai.UpdateKeys(pilot.player, jump);
		ai.Step(jump);
		flagship.Move(visuals, flotsam);
		jump = Command();
	}
	REQUIRE( flagship.IsEnteringHyperspace() );
}
// #endregion mock data



// #region unit tests
TEST_CASE( "A mission to a system that the game has closed is on the map, without its colours", "[layer][chart]" ) {
	World();
	Loaded pilot(Mission("", "Bunker"));
	{
		const Opened map(pilot.player);
		CHECK( map.Row() == "Shut, no known route, east, unexplored, Parcel, Bunker" );
		CHECK( map.Value("layer: reputation") == "reputation: unexplored" );
	}
	// The player was there before that, and the map had a colour for it then.
	pilot.player.Visit(*GameData::Systems().Get("Shut"));
	CHECK( Opened(pilot.player).Value("layer: reputation").empty() );
}

TEST_CASE( "What a wormhole leads to is not told, nor a price as if that were known", "[layer][chart]" ) {
	World();
	Loaded pilot;
	const System &rim = *GameData::Systems().Get("Rim");
	pilot.player.SetSystem(rim);
	pilot.player.Flagship()->SetSystem(&rim);
	pilot.player.Visit(rim);
	Opened map(pilot.player);
	CHECK_FALSE( map.Value("layer: reputation").empty() );
	CHECK( map.Pressed(SDLK_RIGHT) == "???, wormhole" );
	CHECK( map.Value("layer: reputation").empty() );
}

TEST_CASE( "The systems stand by a value, the highest first, the lowest first, or not any more", "[layer][chart]" ) {
	World();
	Loaded pilot;
	pilot.player.Visit(*GameData::Systems().Get("Here"));
	const Opened map(pilot.player);
	const auto Order = [&map](const std::string &value) {
		map.chart.Do(Chart::Use::ORDER, value, Words);
		const Read now = map.chart.Tell({}, Words);
		return Wording::Sentences({now.title, now.row});
	};
	CHECK( Order("layer: visited") == "Systems, highest visited first. Here, you are here" );
	CHECK( Order("layer: visited") == "Systems, lowest visited first. Here, you are here" );
	CHECK( Order("layer: visited") == "Systems. Here, you are here" );
	// By what no system has a height for nothing changes.
	CHECK( Order("layer: government") == "Systems. Here, you are here" );
	CHECK( Order("") == "Systems. Here, you are here" );
}

TEST_CASE( "One route goes past all missions, and names those to which it finds no way", "[layer][chart]" ) {
	World();
	Loaded pilot(Mission("\tstopover Stall\n") + Mission());
	pilot.player.Visit(*GameData::Systems().Get("Here"));
	const Opened map(pilot.player);
	CHECK( map.chart.Do(Chart::Use::MISSIONS, {}, Words) == "No known route to: unexplored system. Mission on Home" );
	CHECK( map.chart.Do(Chart::Use::CALL_BACK, {}, Words) == "Your ships were not sent anywhere from this map." );
}

TEST_CASE( "During a jump a route leads back to a planet in the system that the ship leaves", "[layer][chart]" ) {
	World();
	Loaded pilot;
	PlayerInfo &player = pilot.player;
	player.Visit(*GameData::Systems().Get("Here"));
	player.Visit(*GameData::Systems().Get("There"));
	pilot.Place();
	Depart(pilot);
	Opened map(player);
	CHECK( map.Pressed(SDLK_RIGHT) == "Home, friendly, not yet visited" );
	CHECK( map.chart.Press(SDLK_RETURN, KMOD_NONE, {}, Words) == "" );
	REQUIRE( player.HasTravelPlan() );
	CHECK( player.TravelPlan().front() == GameData::Systems().Get("Here") );
	CHECK( player.TravelDestination() == GameData::Planets().Get("Home") );
}

TEST_CASE( "During a jump a route to where that goes ends there, and lands", "[layer][chart]" ) {
	World();
	Loaded pilot;
	PlayerInfo &player = pilot.player;
	const System &here = *GameData::Systems().Get("Here");
	const System &there = *GameData::Systems().Get("There");
	pilot.Place();
	player.SetSystem(there);
	player.Flagship()->SetSystem(&there);
	player.Visit(here);
	player.Visit(there);
	Depart(pilot);
	// The route goes on, and back again.
	player.TravelPlan() = {&there, &here};
	Opened map(player);
	CHECK( map.Pressed(SDLK_RIGHT) == "Home, friendly, not yet visited" );
	CHECK( map.chart.Press(SDLK_RETURN, KMOD_NONE, {}, Words) == "" );
	CHECK( player.TravelPlan() == std::vector<const System *>{&here} );
	CHECK( player.TravelDestination() == GameData::Planets().Get("Home") );
}

TEST_CASE( "During a jump the keys of the game for the route go on from where that goes", "[layer][chart]" ) {
	World();
	Loaded pilot;
	pilot.Place();
	PlayerInfo &player = pilot.player;
	const System &here = *GameData::Systems().Get("Here");
	const System &there = *GameData::Systems().Get("There");
	player.SetSystem(there);
	player.Flagship()->SetSystem(&there);
	player.Visit(here);
	Depart(pilot);
	Opened map(player);
	map.panel.KeyDown(SDLK_TAB, KMOD_NONE, {}, true);
	REQUIRE( player.TravelPlan().size() == 2 );
	CHECK( player.TravelPlan().back() == &here );
	CHECK( here.Links().contains(player.TravelPlan().front()) );
	for(int i = 0; i < 2; ++i)
	{
		map.panel.KeyDown(SDLK_DELETE, KMOD_NONE, {}, true);
		CHECK( player.TravelPlan() == std::vector<const System *>{&here} );
	}
}
// #endregion unit tests



} // test namespace
