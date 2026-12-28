/* test_help.cpp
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
#include "../../../../source/layer/Help.h"

// ... and any system includes needed for the test file.
#include "../../../../source/ConditionsStore.h"
#include "controls.h"
#include "../../../../source/GameData.h"
#include "../../../../source/layer/Picture.h"
#include "../../../../source/PlayerInfo.h"
#include "../../../../source/layer/Read.h"
#include "screens.h"
#include "universe.h"

#include <algorithm>
#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
using Texts = std::vector<std::string>;

// The data file of the keys as the game loads it, and the controls of ours. This player has so many ships.
PlayerInfo &Owner(int ships)
{
	static UniverseObjects universe;
	// A player that is made looks in it already.
	GameData::SetUniverse(universe);
	static PlayerInfo player;
	static const bool isLoaded = [] { Load(universe, {}, player); return true; }();
	LoadControls(SCREEN_READER);
	player.Conditions().Set("total ships", isLoaded ? ships : 0);
	return player;
}

// Every key that does something there, by itself.
Texts Keys(const Texts &screens, const Read *now = nullptr)
{
	Texts lines = Wording::Paragraphs(Help::Keys(screens, now, Words));
	// Each begins with a tab, and after the last one stands the end of its line.
	CHECK( lines.back().empty() );
	lines.pop_back();
	for(std::string &line : lines)
	{
		CHECK( line.starts_with('\t') );
		line.erase(0, 1);
	}
	return lines;
}

bool Has(const Texts &lines, const std::string &line)
{
	return std::ranges::count(lines, line) == 1;
}
// #endregion mock data



// #region unit tests
TEST_CASE( "The keys of a screen are its buttons, then those that stand on none, each once", "[layer][help]" ) {
	Owner(1);
	const Read trading(Kept("trading", "down"), Words);
	const Texts keys = Keys({"TradingPanel", "PlanetPanel"}, &trading);
	CHECK( keys.front() == "buy x 1, Enter" );
	const auto At = [&keys](const std::string &line) { return std::ranges::find(keys, line) - keys.begin(); };
	CHECK( At("Buy All, U") < At("Next or previous row, Down or Up") );
	for(const char *line : {"Buy All, U", "Next or previous row, Down or Up", "Buy, Space or Plus without Shift",
			"Buy all, Shift B", "Star map, M", "Message log, /"})
		CHECK( Has(keys, line) );
	CHECK( At("Show how fast the game runs, F3") < At("Help, F1") );
	CHECK( keys.back() == "Help, F1" );
}

TEST_CASE( "A button that cannot be pressed is no key, nor what goes with it", "[layer][help]" ) {
	Owner(1);
	Picture picture;
	picture.buttons = {{{}, "_Hire", 'h', false}, {{}, "_Fire", 'f', true}};
	const Read now(picture, Words);
	const Texts keys = Keys({"HiringPanel"}, &now);
	CHECK( Has(keys, "Fire, F") );
	CHECK( Has(keys, "Fire, Minus, Backspace or Delete") );
	CHECK( Has(keys, "Press that button, Enter") );
	CHECK( std::ranges::none_of(keys, [](const std::string &key) { return key.starts_with("Hire"); }) );
}

TEST_CASE( "The page and the list that the player is in have keys of their own", "[layer][help]" ) {
	Owner(1);
	const Read controls(Kept("controls", "opened"), Words);
	const Texts keys = Keys({"PreferencesPanel"}, &controls);
	CHECK( Has(keys, "Give the command another key, Enter") );
	CHECK_FALSE( Has(keys, "Change it, Enter") );
	const Read settings(Kept("settings", "opened"), Words);
	CHECK( Has(Keys({"PreferencesPanel"}, &settings), "Change it, Enter") );
}

TEST_CASE( "Where something is typed no key of ours is left", "[layer][help]" ) {
	Owner(1);
	Picture picture;
	picture.texts = {{0., 0., .5, "Which one?"}, {5., 60., .75, "Jo"}};
	picture.areas = {{{0., 58., 230., 20.}, "faint"}, {{100., 60., 1., 16.}, "medium"}};
	picture.buttons = {{{}, "OK", '\0', true, true}, {{}, "Cancel"}};
	const Read now(picture, Words);
	REQUIRE( now.input );
	const Texts keys = Keys({"DialogPanel"}, &now);
	for(const char *line : {"Take away the last sign, Backspace or Delete", "Close, Escape or Control W",
			"Another button, Left, Right or Tab", "Press the button that is chosen, Enter"})
		CHECK( Has(keys, line) );
	CHECK( std::ranges::none_of(keys, [](const std::string &key) { return key.ends_with("semicolon"); }) );
	CHECK_FALSE( Has(keys, "Press the button that is chosen, Enter or Space") );
}

TEST_CASE( "In flight a key is told when it does something for these ships, and if it is there", "[layer][help]" ) {
	Owner(1);
	const Texts alone = Keys({"MainPanel"});
	CHECK( alone.front() == "Next or previous thing around you, Down or Up" );
	CHECK( Has(alone, "Next or previous value, period or comma") );
	CHECK( Has(alone, "Go there and do what fits, Enter") );
	CHECK_FALSE( Has(alone, "Jump with the whole fleet, Shift J") );
	// No profile of the game has a key for this one.
	CHECK( std::ranges::none_of(alone, [](const std::string &key) { return key.starts_with("Turrets at your"); }) );
	Owner(2);
	CHECK( Has(Keys({"MainPanel"}), "Jump with the whole fleet, Shift J") );
}

TEST_CASE( "How to ask for the keys is said on every screen, and for help where the game has it", "[layer][help]" ) {
	Owner(1);
	CHECK( Help::Ways("BankPanel", Words) == "Help, F1. Keyboard help, Control F1" );
	CHECK( Help::Ways("MenuPanel", Words) == "Keyboard help, Control F1" );
}
// #endregion unit tests



} // test namespace
