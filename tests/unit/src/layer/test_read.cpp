/* test_read.cpp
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
#include "../../../../source/layer/Read.h"

// ... and any system includes needed for the test file.
#include "screens.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace { // test namespace

// #region mock data
using Rows = std::vector<std::vector<std::string>>;

Rows Texts(const std::vector<Picture::Text> &texts)
{
	Rows rows;
	for(const auto &row : Picture::Rows(texts))
	{
		rows.emplace_back();
		for(const Picture::Text &text : row)
			rows.back().push_back(text.text);
	}
	return rows;
}

// The title of the list with the chosen row, and that row.
std::string Chosen(const std::string &screen, const std::string &moment)
{
	const Read read(Kept(screen, moment), Words);
	return (read.title.empty() ? std::string() : read.title + " / ") + read.row;
}

template<class Things>
std::vector<std::string> Said(const Things &things)
{
	std::vector<std::string> texts;
	texts.reserve(things.size());
	for(const auto &thing : things)
		texts.push_back(thing.text);
	return texts;
}

// The values without the buttons, which come after them where the game has a list.
std::vector<std::string> Loose(const Read &read)
{
	std::vector<Read::Value> loose = read.values;
	erase_if(loose, [](const Read::Value &value) { return value.isButton; });
	return Said(loose);
}

std::vector<std::string> Values(const std::string &screen, const std::string &moment = "opened")
{
	return Loose(Read(Kept(screen, moment), Words));
}

// What the screen is about.
std::vector<std::string> About(const Read &read)
{
	std::vector<Read::Value> about = read.values;
	erase_if(about, [](const Read::Value &value) { return !value.isAbout; });
	return Said(about);
}

// A conversation as the game draws it: the story, and under it the answers, of which the first is chosen.
Picture Conversation(const std::vector<std::string> &story, const std::vector<std::string> &answers)
{
	Picture picture;
	double y = 0.;
	for(const std::string &text : story)
		picture.texts.push_back({20., y += 100., .5, text});
	for(std::size_t i = 0; i < answers.size(); ++i)
	{
		// Each is a line higher than the one before it.
		y += 100. + 20. * static_cast<double>(i);
		picture.texts.push_back({5., y, .25, std::to_string(i + 1) + ':'});
		picture.texts.push_back({20., y, .75, answers[i]});
		if(!i)
			picture.areas.push_back({{0., y - 3., 570., 25.}, "faint"});
	}
	return picture;
}

// Under a story the player gives a name, and this is what was typed so far. The caret stands in the first field.
Picture Names(const std::string &first, const std::string &last)
{
	Picture picture = Conversation({"Who are you?\n"}, {});
	picture.texts.push_back({60., 200., .25, "First name:"});
	picture.texts.push_back({290., 200., .25, "Last name:"});
	picture.texts.push_back({535., 200., .75, "[ok]"});
	if(!first.empty())
		picture.texts.push_back({140., 200., .75, first});
	if(!last.empty())
		picture.texts.push_back({370., 200., .5, last});
	picture.areas = {{{135., 197., 150., 20.}, "faint"}, {{365., 197., 150., 20.}, "dark"},
		{{180., 199., 1., 16.}, "dim"}};
	return picture;
}

// The question for the name of a ship, with this typed so far.
Read Naming(const std::string &typed)
{
	Picture picture = Kept("name of a ship", "opened");
	if(!typed.empty())
		picture.texts.push_back({-110., 12., .75, typed});
	return {picture, Words};
}

// The pilots and their saved games, with the pilots as the list that the arrows go through.
Picture Pilots()
{
	Picture picture = Kept("load and save", "opened");
	for(Picture::List &list : picture.lists)
		list.isChosen = !list.isChosen;
	return picture;
}

// The shipyard, with the own ships as the list that the arrows go through.
Picture Mine()
{
	Picture picture = Kept("shipyard", "down");
	for(Picture::List &list : picture.lists)
		list.isChosen = !list.isChosen;
	return picture;
}

// Where this value stands on a screen, or the row if it is empty.
std::vector<double> Place(const std::string &screen, const std::string &moment, const std::string &value)
{
	const Read read(Kept(screen, moment), Words);
	const auto it = std::ranges::find(read.values, value, &Read::Value::text);
	REQUIRE( (value.empty() || it != read.values.end()) );
	const Picture::Place place = value.empty() ? read.place : it->place;
	return {place.x, place.y, place.width, place.height};
}

// What the main menu and the saved games tell of the pilot.
std::vector<std::string> Pilot()
{
	return {"pilot: Rich Test", "picture: ship/star barge", "ship: Calico Doubt", "planet: New Boston",
		"system: Rutilicus", "credits: 4.880M", "date: Thu, 25 Nov 3013", "playtime: 0s"};
}

// A list of one row under a line, as the screens for the preferences draw it.
Picture List()
{
	Picture list;
	list.texts = {{5., 0., 1., "Fleet"}, {200., 0., 1., "Key"}, {5., 25., 1., "Hold _position"}, {205., 25., 1., "["}};
	list.areas = {{{0., 15., 240., 1.}, "medium"}, {{0., 23., 120., 20.}, "faint"}};
	return list;
}
// #endregion mock data



// #region unit tests
TEST_CASE( "Texts are read by row, and from left to right", "[layer][read]" ) {
	CHECK( Picture::Rows({}).empty() );
	const Rows rows = Texts({
		{200., 50., 1., "335"},
		{100., 50., 1., "Food"},
		{100., 10., 1., "Title"},
	});
	CHECK( rows == Rows{{"Title"}, {"Food", "335"}} );
}

TEST_CASE( "Rows that nearly touch stay apart, in whatever order they are drawn", "[layer][read]" ) {
	const Picture::Text a = {30., 0., 1., "a"};
	const Picture::Text b = {20., 5., 1., "b"};
	const Picture::Text c = {10., 10., 1., "c"};
	const Rows rows = {{"a"}, {"b"}, {"c"}};
	CHECK( Texts({a, b, c}) == rows );
	CHECK( Texts({a, c, b}) == rows );
	CHECK( Texts({b, a, c}) == rows );
	CHECK( Texts({b, c, a}) == rows );
	CHECK( Texts({c, a, b}) == rows );
	CHECK( Texts({c, b, a}) == rows );
}

TEST_CASE( "The rows of a screen are those that are seen", "[layer][read]" ) {
	const auto Has = [](const std::string &screen, const std::vector<std::string> &row) {
		return std::ranges::count(Texts(Kept(screen, "opened").texts), row) == 1;
	};
	CHECK( Has("trading", {"Metal", "471", "(high)", "4", "[buy]", "[sell]", "1"}) );
	// At the other side of the screen the name of the system stands five points lower.
	CHECK( Has("flight", {"Navigation:"}) );
	// On the map another name stands one point lower.
	CHECK( Has("map of ships", {"Merak"}) );
}

TEST_CASE( "The chosen row is found in every list of the game", "[layer][read]" ) {
	struct Expected {
		std::string screen;
		std::string opened;
		std::string down;
	};
	const std::vector<Expected> lists = {
		{"controls", "Keyboard Navigation / Forward thrust, W", "Keyboard Navigation / Turn left, A"},
		{"controls 2", "Interface / Show main menu, Escape", "Interface / View star map, M"},
		{"settings", "Display / Main zoom factor, 100", "Display / View zoom factor, 100"},
		{"settings 2", "Flagship Behavior / Control ship with mouse, off",
			"Flagship Behavior / Control ship with orders, on"},
		{"game rules", "Depreciation Settings / Depreciative aging, true", "Depreciation Settings / Minimum value, 25%"},
		{"game rules 2", "System Settings / Universal ramscoop, true", "System Settings / Minimum arrival distance, (unset)"},
		{"plugins", "Installed Plugins: / Trial plugin 01, on", "Installed Plugins: / Trial plugin 02, on"},
		{"sets of rules", "Gamerule Presets: / Default, in use", "Gamerule Presets: / Default, in use"},
		{"sets of keys", "Select a saved controls profile: / Default: Screen reader (WASD)",
			"Select a saved controls profile: / Default: Classic (Arrow Keys)"},
		{"filters of a shop", "Show: / for sale, on", "Show: / installed, on"},
		{"trading", "Clothing, Price 182, (very low), Profit -5, In Hold 1",
			"Metal, Price 471, (high), Profit 4, In Hold 1"},
		{"bank", "Mortgage, Principal 474,668, Interest 0.400%, Term 356, Payment 2,503",
			"You qualify for a new loan of up to 1.981M credits."},
		{"job board", "Missions available here: / Bulk delivery to Amazon",
			"Missions available here: / Delivery to Lodestone"},
		{"new pilot", "Endless Sky", "Deep Desire"},
		{"boarding", "Blaster Turret, value 50,000, size 2 x 15, installed",
			"Heavy Anti-Missile Turret, value 37,500, size 30, installed"},
		{"conversation", "1: \"Yes, my name's Captain Test.\"", "2: \"Depends on what you want.\""},
	};
	for(const auto &[screen, opened, down] : lists)
	{
		CAPTURE( screen );
		CHECK( Chosen(screen, "opened") == opened );
		CHECK( Chosen(screen, "down") == down );
	}
}

TEST_CASE( "A list that has nothing chosen as it opens has after the first arrow", "[layer][read]" ) {
	const std::string ship = "Calico Doubt, flagship, Star Barge, Rutilicus, shields 100%, hull 100%, fuel 300, crew 1";
	CHECK( Chosen("player information", "opened") == "Your ships / nothing chosen" );
	CHECK( Chosen("player information", "down") == "Your ships / " + ship );
	CHECK( Chosen("map of ships", "opened") == "Articles / nothing chosen" );
	CHECK( Chosen("map of ships", "down") == "Transport / Shuttle, 338,000 credits, 500 shields / 600 hull" );
	CHECK( Chosen("map of outfits", "down") == "Guns / Energy Blaster, 16,000 credits, 5 tons of weapon space" );
}

TEST_CASE( "Of several chosen ships the one with the keys is read, and how many there are", "[layer][read]" ) {
	Picture fleet = Kept("player information", "down");
	const auto row = std::ranges::find(fleet.areas, "dimmer", &Picture::Area::color);
	REQUIRE( row != fleet.areas.end() );
	Picture::Area other = *row;
	other.y += 20.;
	other.color = "also chosen";
	// The one over it is drawn first.
	fleet.areas.insert(fleet.areas.begin(), other);
	fleet.lists.front().count = {1, 30, 28};
	const Read read(fleet, Words);
	// The game tells how many, for some may have scrolled out of sight.
	CHECK( read.thing == "Calico Doubt, flagship, 28 chosen" );
	CHECK( read.position == "1 of 30" );
	CHECK( read.count == "30" );
	CHECK( read.columns.front() == "ship" );
}

TEST_CASE( "A key that is a sign gets its name, and a colour behind it its meaning", "[layer][read]" ) {
	Picture list = List();
	CHECK( Read(list, Words).row == "Hold position, left bracket" );
	CHECK( Read(list, Words).title == "Fleet" );
	CHECK( Read(list, Words).columns == std::vector<std::string>{"Key"} );
	// Behind the key alone, it does not make another row the chosen one.
	list.areas.push_back({{190., 23., 50., 20.}, "warning conflict"});
	CHECK( Read(list, Words).row == "Hold position, left bracket, used more than once" );
	const std::string named = Wording::Named("Press \"[\" or \"M\", not \"].\"", Words);
	CHECK( named == "Press \"left bracket\" or \"M\", not \"].\"" );
	CHECK( Wording::Named("???", Words) == "unknown" );
	CHECK( Wording::Named("Who???", Words) == "Who???" );
	CHECK( Wording::Named("----", Words) == "----" );
	CHECK( Wording::Named("\"[\"", Words) == "\"left bracket\"" );
}

TEST_CASE( "Of two lists the one is read that the arrows go through, and it has a name of ours", "[layer][read]" ) {
	const Read saves(Kept("load and save", "opened"), Words);
	CHECK( saves.isList );
	CHECK( saves.title == "Saved games" );
	CHECK( saves.row == "Rich Test" );
	CHECK( saves.others == std::vector<std::string>{"another list: Pilots"} );
	CHECK( Chosen("load and save", "down") == "Saved games / before the loan" );
	// All that is said of the rest: nothing of either list.
	CHECK( Loose(saves) == Pilot() );
}

TEST_CASE( "Of the messages in the log only the chosen one is read, and whether the filter is on", "[layer][read]" ) {
	using Texts = std::vector<std::string>;
	const Read newest(Kept("message log", "opened"), Words);
	CHECK( newest.isList );
	CHECK( newest.title.empty() );
	CHECK( newest.row.starts_with("(Response to your hail) Republic planet") );
	CHECK( newest.position == "33 of 33" );
	CHECK( Said(newest.values) == Texts{"Hide less important messages, off, I", "Clear, C"} );
	// The first is a value, for it is a checkbox as well.
	CHECK_FALSE( newest.values.front().isButton );
	CHECK( newest.values.back().isButton );
	CHECK( Said(newest.buttons) == Said(newest.values) );
}

TEST_CASE( "A filter that hides all messages leaves a list with nothing chosen", "[layer][read]" ) {
	Picture none = Kept("message log", "opened");
	erase_if(none.texts, [](const Picture::Text &text) { return text.list.has_value(); });
	none.areas.clear();
	none.lists.front().count = {};
	CHECK( Read(none, Words).row == "nothing chosen" );
	CHECK( Read(none, Words).isList );
}

TEST_CASE( "A page of the logbook has its year over it, and a subject has nothing", "[layer][read]" ) {
	const Read month(Kept("logbook", "opened"), Words);
	CHECK( month.title == "3013" );
	CHECK( month.row == "November" );
	CHECK( month.position == "4 of 4" );
	const Read factions(Kept("logbook", "down"), Words);
	CHECK( factions.title.empty() );
	CHECK( factions.row == "Factions" );
	CHECK( factions.position == "1 of 4" );
}

TEST_CASE( "An entry of the logbook is one value with its date or its name", "[layer][read]" ) {
	using Texts = std::vector<std::string>;
	const Read month(Kept("logbook", "opened"), Words);
	// Nothing of the map beside it, but for the system that is selected there.
	const std::string entry = "Tue, 16 Nov 3013, Rutilicus: "
		"Finally scraped together enough money to buy a pilot's license. "
		"The interest on the mortgage for my starship is exorbitant. Getting some basic instructions on making a living "
		"as a merchant from an old captain named James.";
	CHECK( Loose(month) == Texts{entry, "Selected system: Rutilicus"} );
	CHECK( month.values.front().name == "Tue, 16 Nov 3013, Rutilicus" );
	CHECK( month.values.front().isOfRow );
	const Read factions(Kept("logbook", "down"), Words);
	REQUIRE( Loose(factions).size() == 4 );
	CHECK( factions.values[1].name == "Republic" );
	CHECK( factions.values[1].text.starts_with("Republic: The government of most of human space.") );
}

TEST_CASE( "A new paragraph of the logbook belongs to the same entry", "[layer][read]" ) {
	Picture picture = Kept("logbook", "opened");
	const auto entry = std::ranges::find_if(picture.texts, [](const Picture::Text &text) {
		return text.text.starts_with("Finally"); });
	REQUIRE( entry != picture.texts.end() );
	entry->text = "It rains.\nI wait.\n";
	CHECK( Loose(Read(picture, Words)).front() == "Tue, 16 Nov 3013, Rutilicus: It rains.\nI wait." );
}

TEST_CASE( "A button that has only a sign says what it does", "[layer][read]" ) {
	const std::vector<std::string> buttons = {"Done, D", "Find, F", "zoom in, plus", "zoom out, dash"};
	CHECK( Said(Read(Kept("logbook", "opened"), Words).buttons) == buttons );
}

TEST_CASE( "The other list can have a row with the same text, or none that is chosen", "[layer][read]" ) {
	Picture picture = Pilots();
	const Read pilots(picture, Words);
	CHECK( pilots.title == "Pilots" );
	CHECK( pilots.row == "Rich Test" );
	CHECK( pilots.place.x == Read(Kept("load and save", "opened"), Words).place.x - 360. );
	CHECK( Loose(pilots) == Pilot() );
	erase_if(picture.areas, [](const Picture::Area &area) { return area.x < -400.; });
	const Read none(picture, Words);
	CHECK( none.isList );
	CHECK( none.row == "nothing chosen" );
}

TEST_CASE( "What a colour means is said with the first text that stands on it", "[layer][read]" ) {
	Picture list = List();
	list.texts.push_back({230., 25., 1., "Up"});
	// Behind one value.
	list.areas.push_back({{190., 23., 30., 20.}, "warning conflict"});
	const Read key(list, Words);
	CHECK( key.thing == "Hold position" );
	CHECK( Said(key.values) == std::vector<std::string>{"left bracket, used more than once", "Up"} );
	// Behind the row, where the chosen one has its own.
	list.areas.pop_back();
	list.areas.back().color = "locked";
	const Read row(list, Words);
	CHECK( row.thing == "Hold position, locked" );
	CHECK( Said(row.values) == std::vector<std::string>{"left bracket", "Up"} );
}

TEST_CASE( "A label without its value says nothing", "[layer][read]" ) {
	using Texts = std::vector<std::string>;
	Picture picture = Kept("main menu", "opened");
	for(const std::string text : {"New Boston", "0s"})
		std::ranges::find(picture.texts, text, &Picture::Text::text)->text.clear();
	Texts values = Said(Read(picture, Words).values);
	values.pop_back();
	const Texts pilot = {"pilot: Rich Test", "picture: ship/star barge", "ship: Calico Doubt", "system: Rutilicus",
		"credits: 4.880M", "date: Thu, 25 Nov 3013"};
	CHECK( values == pilot );
	// Of two in a row only the one that is empty; and a text that is no label stays.
	picture = {};
	picture.texts = {{0., 0., 1., "hull:"}, {50., 0., 1., ""}, {200., 0., 1., "cost:"}, {250., 0., 1., "4,000"},
		{0., 40., 1., "New Boston"}, {50., 40., 1., ""}, {0., 80., 1., ""}};
	CHECK( Said(Read(picture, Words).values) == Texts{"cost: 4,000", "New Boston"} );
	// Nor does it give a bar its name, or a list a row.
	picture.texts = {{0., 0., 1., "Music"}, {0., 10., 1., ""}};
	picture.bars = {{{0., 20., 50., 5.}, "volume", 1.}};
	picture.areas = {{{0., 8., 50., 10.}, "faint"}};
	const Read music(picture, Words);
	CHECK( music.bars.front().text == "Music, 100 percent" );
	CHECK_FALSE( music.isList );
}

TEST_CASE( "A row that has scrolled out of a list is not its title", "[layer][read]" ) {
	Picture list = List();
	list.texts.push_back({5., 5., 1., "Out of sight", false});
	CHECK( Read(list, Words).title == "Fleet" );
	// The chosen one is on its way back, and passes behind the title.
	list.areas[1].y = -40.;
	list.texts[2].y = list.texts[3].y = -38.;
	list.texts[2].isInSight = list.texts[3].isInSight = false;
	CHECK( Read(list, Words).title == "Fleet" );
	CHECK( Read(list, Words).row == "Hold position, left bracket" );
}

TEST_CASE( "A screen says the page that is open, and a dialog the button that is chosen", "[layer][read]" ) {
	CHECK( Read(Kept("volumes", "opened"), Words).page == "Audio" );
	CHECK( Read(Kept("settings", "opened"), Words).page == "Settings" );
	CHECK( Read(Kept("trading", "opened"), Words).page.empty() );
	CHECK( Read(Kept("game rules", "opened"), Words).page == "Gamerules" );
	CHECK( Read(Kept("sets of rules", "opened"), Words).page == "Presets" );
	const Read dialog(Kept("sets of keys", "opened"), Words);
	CHECK( dialog.page.empty() );
	CHECK( dialog.button == "Load" );
	CHECK( Said(dialog.buttons) == std::vector<std::string>{"Load, chosen", "Cancel", "Delete, unavailable"} );
}

TEST_CASE( "A picture means something in the row that it stands in", "[layer][read]" ) {
	Picture list = List();
	list.sprites = {{{-20., 23., 20., 20.}, "ui/unchecked"}, {{-20., 43., 20., 20.}, "ui/checked"}};
	CHECK( Read(list, Words).row == "Hold position, left bracket, off" );
}

TEST_CASE( "The name of a bar stands over it", "[layer][read]" ) {
	const std::vector<std::string> bars = {"Music, 100 percent", "UI, 100 percent", "Anti-Missiles, 100 percent",
		"Weapons, 100 percent", "Engines, 100 percent", "Afterburners, 100 percent", "Hyperdrives, 100 percent",
		"Explosions, 100 percent", "Scans, 100 percent", "Environment, 100 percent", "Alerts, 100 percent",
		"Master volume, 13 percent"};
	const Read volumes(Kept("volumes", "opened"), Words);
	CHECK( volumes.row.empty() );
	CHECK( volumes.title.empty() );
	CHECK( Said(volumes.Things()) == bars );
}

TEST_CASE( "A button is said with its key, and that it does nothing now", "[layer][read]" ) {
	const std::vector<std::string> menu = {"Enter Ship, E", "Manage Pilots..., M", "Quit, Q", "Preferences..., P"};
	CHECK( Said(Read(Kept("main menu", "opened"), Words).Things()) == menu );
	const std::vector<std::string> pilots = {"New Pilot, N", "Delete, D", "Open Saves, O", "Add Snapshot, A",
		"Remove, Shift R, unavailable", "Back to Menu, B", "Load Game, L"};
	CHECK( Said(Read(Kept("load and save", "opened"), Words).buttons) == pilots );
	// But for that of the page that is open.
	const std::vector<std::string> settings = {"Controls, C", "Plugins, P", "Audio, A", "Next, N",
		"Previous, R, unavailable", "Back to Menu..., B"};
	CHECK( Said(Read(Kept("settings", "opened"), Words).buttons) == settings );
}

TEST_CASE( "The values are those of the row, and then what no other key says", "[layer][read]" ) {
	using Texts = std::vector<std::string>;
	const std::string volume = "Master volume, 13 percent";
	const std::string hint = "Additional info. Press 'x' over a setting to reset it to its default value.";
	CHECK( Values("settings") == Texts{"100", hint, volume} );
	CHECK( Values("settings 2") == Texts{"off", hint, volume} );
	const std::string shared = "Additional info. Press 'x' over controls to unbind them. "
		"Controls can share the same keybind.";
	CHECK( Values("controls") == Texts{"W", shared, volume} );
	const std::string rule = "Additional info. Press 'x' over a rule to reset it to the value from the chosen preset.";
	CHECK( Values("game rules") == Texts{"true", rule} );
	CHECK( Values("game rules 2") == Texts{"true", rule} );
	const Texts set = {"in use", "The default set of gamerules around which the game is developed.",
		"Additional info. Press Enter on a preset to activate it."};
	CHECK( Values("sets of rules") == set );
	// The list goes on out of sight.
	const std::string about = "A plugin that does nothing, to have one on the screen.";
	CHECK( Values("plugins") == Texts{"on", "Version: 1.2 " + about, volume} );
	CHECK( Values("sets of keys").empty() );
	CHECK( Values("volumes").empty() );
}

TEST_CASE( "A row and a value have the place where they begin, or that of the picture", "[layer][read]" ) {
	using Place4 = std::vector<double>;
	const Picture settings = Kept("settings", "opened");
	const auto name = std::ranges::find(settings.texts, "Main zoom factor", &Picture::Text::text);
	CHECK( Place("settings", "opened", "") == Place4{name->x, name->y, 0., 0.} );
	// A heading with a value of its own is one, and so is what stands under it.
	CHECK( Place("player information", "opened", "piracy threat: 0%") == Place4{-490., -95., 0., 0.} );
	CHECK( Place("player information", "opened", "rank: 0 - harmless") == Place4{-490., -165., 0., 0.} );
	const Picture plugins = Kept("plugins", "opened");
	const auto box = std::ranges::find(plugins.sprites, "ui/checked", &Picture::Sprite::name);
	CHECK( Place("plugins", "opened", "on") == Place4{box->x, box->y, box->width, box->height} );
}

TEST_CASE( "At the main menu the pilot comes first, and all of the credits last", "[layer][read]" ) {
	const Read menu(Kept("main menu", "opened"), Words);
	const std::vector<std::string> values = Said(menu.values);
	CHECK( About(menu) == std::vector<std::string>{"pilot: Rich Test"} );
	REQUIRE( values.size() == 9 );
	// Her ship is only drawn.
	CHECK( values[1] == "picture: ship/star barge" );
	CHECK( values[7] == "playtime: 0s" );
	CHECK( values[8].starts_with("Welcome to Endless Sky! version") );
	CHECK( Values("main menu", "down") == values );
}

TEST_CASE( "At a new pilot the description comes first, and what is not known has a name", "[layer][read]" ) {
	const std::vector<std::string> start = Values("new pilot");
	REQUIRE( start.size() == 7 );
	CHECK( start[0].starts_with("You grew up on New Boston") );
	CHECK( start[1] == "name: Endless Sky" );
	CHECK( start[6] == "debt: 480,000" );
	Picture locked = Kept("new pilot", "opened");
	locked.areas.front().y += 80.;
	for(const std::string text : {"Rutilicus", "New Boston"})
		std::ranges::find(locked.texts, text, &Picture::Text::text)->text = "???";
	const Read read(locked, Words);
	CHECK( read.row == "unknown" );
	CHECK( std::ranges::count(read.values, "planet: unknown", &Read::Value::text) == 1 );
}

TEST_CASE( "At boarding what can be taken is the list, and beside it stand the odds of a capture", "[layer][read]" ) {
	using Texts = std::vector<std::string>;
	const Read boarding(Kept("boarding", "opened"), Words);
	CHECK( boarding.title.empty() );
	CHECK( boarding.columns == Texts{"item", "value", "size"} );
	CHECK( Loose(boarding).front() == "value 50,000" );
	// Nothing of the other things that can be taken.
	Texts names;
	for(const Read::Value &value : boarding.values)
		if(!value.isInRow && !value.isButton)
			names.push_back(value.name);
	const Texts expected = {"your ship", "enemy ship", "capture odds", "expected casualties", "survival odds",
		"expected casualties", "cargo space free"};
	CHECK( names == expected );
	CHECK( std::ranges::count(Loose(boarding), "your ship: crew 1, attack 1.0, defense 2.0") == 1 );
}

TEST_CASE( "What there is no room for has another colour, and that is said", "[layer][read]" ) {
	Picture full = Kept("boarding", "opened");
	for(Picture::Text &text : full.texts)
		if(text.isChosen)
			text.color = "no room";
	CHECK( Read(full, Words).thing == "Blaster Turret, no room" );
}

TEST_CASE( "A ship with nothing left to take still has its list, and the odds", "[layer][read]" ) {
	Picture picture = Kept("boarding", "opened");
	erase_if(picture.texts, [](const Picture::Text &text) { return text.list.has_value(); });
	erase_if(picture.sprites, [](const Picture::Sprite &sprite) { return sprite.list.has_value(); });
	erase_if(picture.areas, [](const Picture::Area &area) { return area.color == "faint"; });
	picture.lists.front().count.rows = 0;
	const Read read(picture, Words);
	CHECK( read.isList );
	CHECK( read.row == "nothing chosen" );
	CHECK( read.position.empty() );
	CHECK( Loose(read).front() == "your ship: crew 1, attack 1.0, defense 2.0" );
	CHECK( Loose(read).back() == "cargo space free: 45" );
}

TEST_CASE( "Of a ship that cannot be captured nothing is said of the odds", "[layer][read]" ) {
	Picture picture = Kept("boarding", "opened");
	for(Picture::Text &text : picture.texts)
		if(text.x > 100. && Wording::IsNumber(text.text))
			text.text.clear();
	std::vector<Read::Value> values = Read(picture, Words).values;
	erase_if(values, [](const Read::Value &value) { return value.isInRow || value.isButton; });
	CHECK( Said(values) == std::vector<std::string>{"cargo space free: 45"} );
}

TEST_CASE( "So many times a number is a number as well", "[layer][read]" ) {
	for(const std::string number : {"30", "50,000", "74.746M", "2 x 15", "58 x 1"})
		CHECK( Wording::IsNumber(number) );
	for(const std::string text : {"", "x", "2 x", "x 15", "2 tons", "F1", "10 x y", "Thu, 25 Nov 3013"})
		CHECK_FALSE( Wording::IsNumber(text) );
}

TEST_CASE( "What a click does with a row is no part of it, and tells which rows there are", "[layer][read]" ) {
	using Texts = std::vector<std::string>;
	const Read trading(Kept("trading", "down"), Words);
	CHECK( trading.uses == Texts{"buy x 1, Enter"} );
	CHECK( trading.title.empty() );
	CHECK( trading.columns == Texts{"Commodity", "Price", "Profit", "In Hold"} );
	const Texts metal = {"Price 471", "(high)", "Profit 4", "In Hold 1", "38 tons of mission cargo.", "free: 45"};
	CHECK( Loose(trading) == metal );
	// The salaries stand between two rows that can be chosen, and cannot be themselves.
	const Texts below = {"Crew Salaries, Payment 200", "Your Salary Income, Payment -750", "total: 1,953",
		"Your credit score is 409."};
	Texts debt = {"Principal 474,668", "Interest 0.400%", "Term 356", "Payment 2,503"};
	debt.insert(debt.end(), below.begin(), below.end());
	CHECK( Values("bank") == debt );
	CHECK( Values("bank", "down") == below );
	Picture large = Kept("bank", "opened");
	std::ranges::find(large.texts, "474,668", &Picture::Text::text)->text = "74.746M";
	CHECK( Said(Read(large, Words).values).front() == "Principal 74.746M" );
	CHECK( Read(Kept("bank", "opened"), Words).uses == Texts{"pay extra, Enter"} );
	CHECK( Read(Kept("bank", "down"), Words).uses == Texts{"apply, Enter"} );
}

TEST_CASE( "A good that is not for sale is a row, and salaries that are overdue are none", "[layer][read]" ) {
	Picture trading = Kept("trading", "opened");
	const std::vector<std::string> before = Said(Read(trading, Words).values);
	for(const auto &[x, text] : {std::pair(-230., "Water"), std::pair(-110., "----"), std::pair(-70., "(not for sale)")})
		trading.texts.push_back({x, 305., .5, text});
	CHECK( Said(Read(trading, Words).values) == before );
	// The area behind the last row lies behind the next text as well.
	trading.areas.front().y = 303.;
	CHECK( Read(trading, Words).row == "Water, ----, (not for sale)" );
	Picture bank = Kept("bank", "opened");
	bank.texts.push_back({-120., 125., .5, "900"});
	bank.texts.push_back({-40., 125., .5, "(overdue)"});
	const std::vector<std::string> values = Said(Read(bank, Words).values);
	CHECK( std::ranges::count(values, "Crew Salaries, Principal 900, (overdue), Payment 200") == 1 );
}

TEST_CASE( "A list of the game can be there without a chosen row", "[layer][read]" ) {
	Picture picture = Kept("trading", "opened");
	erase_if(picture.areas, [](const Picture::Area &area) { return area.height == 20.; });
	const Read trading(picture, Words);
	CHECK( trading.isList );
	CHECK( trading.row == "nothing chosen" );
	CHECK( trading.thing.empty() );
	CHECK( trading.uses.empty() );
	CHECK( Loose(trading) == std::vector<std::string>{"38 tons of mission cargo.", "free: 45"} );
}

TEST_CASE( "Beside a list of the game the buttons come after the values", "[layer][read]" ) {
	const Read bank(Kept("bank", "opened"), Words);
	CHECK( bank.values.back().isButton );
	CHECK( bank.values.back().text == "Pay All, A" );
	CHECK( std::ranges::count(Read(Kept("hiring", "opened"), Words).values, true, &Read::Value::isButton) == 0 );
}

TEST_CASE( "No two values have the same name and number", "[layer][read]" ) {
	// Or the player would go round in a circle.
	for(const std::string screen : {"outfitter", "shipyard", "trading", "settings", "main menu"})
	{
		std::set<std::tuple<std::string, std::size_t, bool>> names;
		for(const Read::Value &value : Read(Kept(screen, "down"), Words).values)
			CHECK( names.emplace(value.name, value.number, value.isInRow).second );
	}
}

TEST_CASE( "Values that come in later are counted with the others, and one without a text is none", "[layer][read]" ) {
	Read now({}, Words);
	now.Insert(now.values.end(), {{"license", false, "Pilot"}, {"license", false, "City-Ship"}});
	now.Insert(now.values.begin(), {{"license", false, "Militia"}, {"license", true, "none"}, {"license", false, ""}});
	std::vector<std::size_t> numbers;
	std::ranges::transform(now.values, std::back_inserter(numbers), &Read::Value::number);
	CHECK( numbers == std::vector<std::size_t>{0, 0, 1, 2} );
}

TEST_CASE( "A table that the arrows do not go through is no list", "[layer][read]" ) {
	CHECK( Read(Kept("settings", "opened"), Words).isList );
	CHECK( Read(Kept("bank", "opened"), Words).isList );
	CHECK_FALSE( Read(Kept("hiring", "opened"), Words).isList );
}

TEST_CASE( "In a table without a chosen row the numbers have the names of their columns too", "[layer][read]" ) {
	using Texts = std::vector<std::string>;
	const Read hiring(Kept("hiring", "opened"), Words);
	CHECK( hiring.title.empty() );
	CHECK( hiring.columns == Texts{"flagship", "entire fleet", "salary"} );
	const Texts crew = {"bunks, flagship 3, entire fleet 12", "required crew, flagship 1, entire fleet 3, salary 200",
		"extra crew, flagship 0, salary 0", "passenger space, flagship 2, entire fleet 9", "passengers, entire fleet 3"};
	Texts values = Said(hiring.values);
	// A sentence goes on in the next row.
	const std::string advice = "(Extra crew for your flagship increases your odds of capturing ships, "
		"and once you capture a ship you need crew members to serve on it.)";
	CHECK( values.back() == advice );
	values.pop_back();
	CHECK( values == crew );
}

TEST_CASE( "A screen is about its first text, but for one with a list or a table", "[layer][read]" ) {
	const std::vector<std::string> planet = About(Read(Kept("planet", "opened"), Words));
	REQUIRE( planet.size() == 1 );
	CHECK( planet.front().starts_with("New Boston is a completely unremarkable world") );
	for(const std::string screen : {"trading", "bank", "hiring", "settings", "volumes"})
	{
		CAPTURE( screen );
		CHECK( About(Read(Kept(screen, "opened"), Words)).empty() );
	}
}

TEST_CASE( "Labels alone in a row stand over their values", "[layer][read]" ) {
	using Texts = std::vector<std::string>;
	Picture picture;
	picture.texts = {{-340., -108., 1., "Merchant:"}, {-340., -80., 1., "Buy low."}, {500., -100., 1., "Sol"}};
	CHECK( Said(Read(picture, Words).values) == Texts{"Merchant: Buy low.", "Sol"} );
	picture.texts = {{0., 0., 1., "free:"}, {100., 0., 1., "bunks:"}, {0., 20., 1., "45 tons"}, {100., 20., 1., "6"}};
	CHECK( Said(Read(picture, Words).values) == Texts{"free: 45 tons", "bunks: 6"} );
	// This one stands over other labels, and this one over a list.
	picture.texts = {{0., 0., 1., "speed:"}, {0., 20., 1., "top:"}, {50., 20., 1., "7"}};
	CHECK( Said(Read(picture, Words).values) == Texts{"speed:", "top: 7"} );
	picture.texts = {{0., 0., 1., "prices:"}, {0., 20., 1., "Food"}, {50., 20., 1., "307"}};
	CHECK( Said(Read(picture, Words).values) == Texts{"prices:", "Food, 307"} );
}

TEST_CASE( "What lies under a screen and is in sight belongs to it", "[layer][read]" ) {
	const Read bank = Whole(KeptAll("bank", "opened"));
	const auto Has = [&bank](const std::string &text, bool isUnder) {
		const auto it = std::ranges::find(bank.values, text, &Read::Value::text);
		return it != bank.values.end() && it->isUnder == isUnder;
	};
	CHECK( Has("Your credit score is 409.", false) );
	Picture under;
	under.texts = {{0., 0., 1., "It rains."}};
	const std::vector<Read::Value> values = Read({}, Words, {&under}).values;
	CHECK( Said(values) == std::vector<std::string>{"It rains."} );
	CHECK( values.front().isUnder );
	// The preferences hide the menu that they were opened from.
	CHECK( KeptAll("settings", "opened").size() == 1 );
}

TEST_CASE( "The buttons under a screen come after its own", "[layer][read]" ) {
	const Read bank = Whole(KeptAll("bank", "opened"));
	const std::vector<std::string> buttons = {"Pay All, A", "Back, L", "Trading, T", "Job Board, J", "Player Info, I",
		"Bank, B", "Spaceport, P", "Shipyard, S", "Outfitter, O", "Hire Crew, H", "Depart, D"};
	CHECK( Said(bank.buttons) == buttons );
	// Both have an H, and the first screen gets it.
	const Read hiring = Whole(KeptAll("hiring", "opened"));
	CHECK( std::ranges::count(hiring.buttons, 'h', &Read::Thing::key) == 1 );
	CHECK( hiring.buttons.front().text == "Hire, H" );
}

TEST_CASE( "A screen with nothing of its own but texts is told from one with buttons", "[layer][read]" ) {
	CHECK( Whole(KeptAll("spaceport", "opened")).isText );
	CHECK_FALSE( Whole(KeptAll("planet", "opened")).isText );
	CHECK_FALSE( Whole(KeptAll("trading", "opened")).isText );
}

TEST_CASE( "A list is as long as its rows follow each other, also while it scrolls", "[layer][read]" ) {
	using Texts = std::vector<std::string>;
	Picture list = List();
	// While it does, a row can stand anywhere between two points of the screen.
	const double between = .7;
	for(const double y : {5., 45., 65.})
		list.texts.push_back({5., y + between, 1., "Another row", y > 15.});
	list.texts[2].y = list.texts[3].y = 25. + between;
	list.texts.push_back({5., 80., 1., "Below the list"});
	CHECK( Said(Read(list, Words).values) == Texts{"left bracket", "Below the list"} );
	// This stands over the rows, but not at the height of one.
	list.texts.push_back({5., 54., 1., "What this does"});
	CHECK( Said(Read(list, Words).values) == Texts{"left bracket", "What this does", "Below the list"} );
}

TEST_CASE( "A value has the name of its column or its label, and a number where names are the same", "[layer][read]" ) {
	const std::vector<Read::Value> values = Read(Kept("trading", "down"), Words).values;
	const auto Named = [&values](const std::string &name, std::size_t number) {
		const auto it = std::ranges::find_if(values, [&name, number](const Read::Value &value) {
			return value.name == name && value.number == number; });
		return it == values.end() ? std::string() : it->text;
	};
	CHECK( Named("Price", 0) == "Price 471" );
	CHECK( Named("Price", 1) == "(high)" );
	CHECK( Named("In Hold", 0) == "In Hold 1" );
	CHECK( Named("free", 0) == "free: 45" );
}

TEST_CASE( "Each line is a paragraph, but where there are blank lines those stand between them", "[layer][read]" ) {
	CHECK( Wording::Plain("\tIt _rains.\n\tYou  wait.\n") == "It rains.\nYou wait." );
	// A line that goes on is no other one.
	const std::string author = "This makes\r\nso much possible\r\n  tibetiroka\r\n";
	CHECK( Wording::Plain(author) == "This makes so much possible\ntibetiroka" );
	const std::string plugin = "\n \nVersion: 1.2 \nAuthors: Ann, Bob\r\nRequires:\n  - Another\n\t\n\n"
		"\tDoes nothing!\n\n";
	CHECK( Wording::Plain(plugin) == "Version: 1.2. Authors: Ann, Bob. Requires: - Another\nDoes nothing!" );
	CHECK( Wording::Plain("Sold\n\nand bought") == "Sold and bought" );
	// So a window with help has them under its title.
	CHECK( Wording::Plain("Map:\n\nThis is a map.\n\tEnter goes there.\n") == "Map:\nThis is a map.\nEnter goes there." );
	CHECK( Wording::Plain(" \n\n").empty() );
	CHECK( Wording::Paragraphs("One.\nTwo.") == std::vector<std::string>{"One.", "Two."} );
	CHECK( Wording::Paragraphs("").empty() );
}

TEST_CASE( "In a shop the chosen tile is the row, and its kind the title", "[layer][read]" ) {
	using Texts = std::vector<std::string>;
	const Read shuttle(Kept("shipyard", "down"), Words);
	CHECK( shuttle.isList );
	CHECK( shuttle.title == "Transport" );
	CHECK( shuttle.count == "1" );
	CHECK( shuttle.row == "Shuttle" );
	CHECK( shuttle.others == Texts{"another list: Your ships, Calico Doubt"} );
	const Read blaster(Kept("outfitter", "down"), Words);
	CHECK( blaster.title == "Guns" );
	CHECK( blaster.row == "Energy Blaster, in storage: 2" );
	CHECK( Said(blaster.buttons).front() == "Buy, B, unavailable" );
}

TEST_CASE( "Each value is said with that of what it is compared with", "[layer][read]" ) {
	Read shuttle(Kept("map of ships", "down"), Words);
	const std::vector<std::string> before = Said(shuttle.values);
	Picture barge;
	barge.texts = {{0., 0., 1., "cost:"}, {90., 0., 1., "395,000"}, {0., 20., 1., "movement (full - no cargo):"},
		{0., 60., 1., "drone bays free:"}, {90., 60., 1., "2 / 2"}};
	shuttle.Compare("Star Barge", barge, Words);
	const std::vector<std::string> values = Said(shuttle.values);
	const auto Count = [&values](const std::string &text) { return std::ranges::count(values, text); };
	CHECK( Count("cost: 338,000. Star Barge: 395,000") == 1 );
	// What the one has and the other has not, comes last of what is about them.
	const auto alone = std::ranges::find(shuttle.values, "Star Barge: drone bays free: 2 / 2", &Read::Value::text);
	REQUIRE( alone != shuttle.values.end() );
	CHECK( std::next(alone) != shuttle.values.end() );
	CHECK( !std::next(alone)->isOfRow );
	CHECK( Count("hull: 600") == 1 );
	// A label over other labels has nothing to compare.
	CHECK( values.size() == before.size() + 1 );
}

TEST_CASE( "A text that begins at a checkbox says whether it is on", "[layer][read]" ) {
	Picture picture = Kept("outfitter", "opened");
	const auto Count = [&picture](const std::string &text) {
		return std::ranges::count(Loose(Read(picture, Words)), text);
	};
	CHECK( Count("Show outfits in cargo, on") == 1 );
	for(Picture::Sprite &sprite : picture.sprites)
		if(sprite.name == "ui/checked")
			sprite.name = "ui/unchecked";
	CHECK( Count("Show outfits in cargo, off") == 1 );
	// What stands on another height is about another text.
	CHECK( Count("You have: 4.880M credits") == 1 );
}

TEST_CASE( "In a shop nothing is chosen at first, and that is said under the name of the list", "[layer][read]" ) {
	const Read none(Kept("outfitter", "opened"), Words);
	CHECK( none.title == "Articles" );
	CHECK( none.row == "nothing chosen" );
	CHECK( Said(none.values).front() == "Nothing Selected" );
}

TEST_CASE( "What is about the chosen article comes first, and nothing of the other list", "[layer][read]" ) {
	const std::vector<Read::Value> values = Read(Kept("shipyard", "down"), Words).values;
	const std::vector<std::string> said = Values("shipyard", "down");
	CHECK( said.front().starts_with("Although Betelgeuse Shipyards produces") );
	CHECK( said[1] == "model: Shuttle" );
	CHECK( said.back() == "Quantity: 1" );
	CHECK( std::ranges::count(said, "model: Star Barge") == 0 );
	const auto IsOfRow = [&values](const std::string &text) {
		return std::ranges::find(values, text, &Read::Value::text)->isOfRow;
	};
	CHECK( IsOfRow("cost: 338,000") );
	CHECK_FALSE( IsOfRow("You have: 4.880M credits") );
}

TEST_CASE( "What stands on the small picture of her ship is said with its name", "[layer][read]" ) {
	const Picture before = Mine();
	const auto icon = std::ranges::find(before.sprites, "ui/icon selected", &Picture::Sprite::name);
	REQUIRE( icon != before.sprites.end() );
	const Picture::Sprite &first = *icon;
	Picture picture = before;
	picture.sprites.push_back({{first.x + 10., first.y + 10., 9., 9.}, "ui/error", "ships"});
	picture.areas.push_back({{first.x + 40., first.y + 40., 4., 4.}, "parked"});
	const Read ship(picture, Words);
	CHECK( ship.thing == "Calico Doubt, cannot fly, parked" );
	// There the game explains it.
	CHECK( ship.place.x == first.x );
	CHECK( ship.place.width == first.width );
	// With another one chosen beside it, of how many each is so.
	Picture::Sprite second = first;
	second.x += first.width;
	picture.sprites.push_back(second);
	picture.areas.push_back({{second.x + 40., second.y + 40., 4., 4.}, "parked"});
	CHECK( Read(picture, Words).thing == "Calico Doubt, 1 cannot fly, 2 chosen, 2 parked" );
}

TEST_CASE( "A text on the chosen tile can begin before it, and one on another is not its kind", "[layer][read]" ) {
	Picture picture = Kept("outfitter", "down");
	const auto stored = std::ranges::find(picture.texts, "in storage: 2", &Picture::Text::text);
	REQUIRE( stored != picture.texts.end() );
	CHECK( stored->isChosen );
	stored->x -= 100.;
	CHECK( Read(picture, Words).row == "Energy Blaster, in storage: 2" );
	// The one under it, with a long text on this one.
	stored->isChosen = false;
	const std::vector<std::string> rows = Said(Read(picture, Words).values);
	CHECK( std::ranges::count(rows, "in storage: 2") == 0 );
}

TEST_CASE( "What is chosen in the other list is all of its row, or that nothing is", "[layer][read]" ) {
	using Texts = std::vector<std::string>;
	Picture picture = Kept("outfitter", "down");
	for(Picture::List &list : picture.lists)
		list.isChosen = !list.isChosen;
	CHECK( Said(Read(picture, Words).aside) == Texts{"Energy Blaster, in storage: 2"} );
	Picture none = Kept("outfitter", "opened");
	for(Picture::List &list : none.lists)
		list.isChosen = !list.isChosen;
	CHECK( Said(Read(none, Words).aside) == Texts{"Articles, nothing chosen"} );
}

TEST_CASE( "Of a ship each part of the screen is read by itself, and all of it is about the ship", "[layer][read]" ) {
	using Texts = std::vector<std::string>;
	const Read ship(Kept("ship information", "opened"), Words);
	CHECK( ship.page == "Ship Info" );
	CHECK( ship.title.empty() );
	CHECK( ship.row == "ship: Calico Doubt" );
	CHECK( ship.values.front().text == "model: Star Barge" );
	CHECK( About(ship).empty() );
	// One of each part, at the same height as something in another one.
	const Texts parts = {"cost (99%): 333,732", "D14-RN Shield Generator, 1", "[empty], turret 1, front", "Metal, 1"};
	const auto IsOnce = [&ship](const std::string &text) {
		return std::ranges::count_if(ship.values, [&text](const Read::Value &value) {
			return value.isOfRow && value.text == text; }) == 1;
	};
	CHECK( std::ranges::all_of(parts, IsOnce) );
}

TEST_CASE( "What is aboard is a list with headings, and there the ship is something else", "[layer][read]" ) {
	Picture picture = Kept("ship information", "down");
	const Read outfit(picture, Words);
	CHECK( outfit.title == "Systems" );
	CHECK( outfit.row == "Hyperdrive, 1" );
	CHECK( std::ranges::none_of(outfit.values, &Read::Value::isOfRow) );
	CHECK( std::ranges::count(Loose(outfit), "model: Star Barge") == 1 );
	// A weapon that is being moved.
	const auto row = std::ranges::find(picture.areas, "faint", &Picture::Area::color);
	REQUIRE( row != picture.areas.end() );
	row->color = "picked up";
	picture.sprites.push_back({*row, "gun", "aboard", 3});
	CHECK( Read(picture, Words).row == "Hyperdrive, picked up, 1, gun 3" );
}

TEST_CASE( "Numbers have the names that stand over them, also without a line between", "[layer][read]" ) {
	const std::vector<std::string> said = Values("shipyard", "down");
	CHECK( std::ranges::count(said, "idle: energy 72, heat 114") == 1 );
	CHECK( std::ranges::count(said, "energy, heat") == 0 );
}

TEST_CASE( "Her own ship has the same values under the same names", "[layer][read]" ) {
	const Read ship(Mine(), Words);
	CHECK( ship.title == "Your Ships:" );
	CHECK( ship.row == "Calico Doubt" );
	CHECK( ship.others == std::vector<std::string>{"another list: Articles, Shuttle"} );
	CHECK( Said(ship.values).front().starts_with("The Syndicate CT-50 Star Barge") );
	// Of what stands between brackets the name knows nothing.
	const auto cost = std::ranges::find(ship.values, "cost", &Read::Value::name);
	REQUIRE( cost != ship.values.end() );
	CHECK( cost->text == "cost (99%): 333,732" );
}

TEST_CASE( "Between two texts comes a full stop, but not after one that ends by itself", "[layer][read]" ) {
	CHECK( Wording::Sentences({"Bank", "Food", "", "Metal"}) == "Bank. Food. Metal" );
	CHECK( Wording::Sentences({"Sold.", "News:", "It rains!", "End"}) == "Sold. News: It rains! End" );
	CHECK( Wording::Sentences({"\"Yes.\"", "(He goes.)", "\"a\"", "b"}) == "\"Yes.\" (He goes.) \"a\". b" );
}

TEST_CASE( "A conversation is about its story, and the arrows go through the answers", "[layer][read]" ) {
	using Texts = std::vector<std::string>;
	Picture picture = Conversation({"\tIt rains.\n\tYou wait for:\n", "\tA man comes.\n"}, {"\t\"Hello.\"\n", "\tLeave.\n",
		"\tLeave him and never come back.\n"});
	const Read read(picture, Words);
	CHECK( read.isList );
	CHECK( read.row == "1: \"Hello.\"" );
	CHECK( About(read) == Texts{"It rains.\nYou wait for:", "A man comes."} );
	CHECK( Said(read.values) == About(read) );
	CHECK( read.values.front().name.empty() );
	// All that can be answered.
	CHECK( read.answers == Texts{"2: Leave.", "3: Leave him and never come back."} );
	CHECK( read.uses.empty() );
	// One that cannot be given is only darker.
	picture.areas.front().color = "unavailable";
	CHECK( Read(picture, Words).row == "1: \"Hello.\", unavailable" );
}

TEST_CASE( "At the end of a conversation Enter does what stands there", "[layer][read]" ) {
	Picture picture = Conversation({"\tHe goes.\n", "\tYou too.\n"}, {});
	picture.texts.push_back({500., 300., .75, "[done]"});
	const Read read(picture, Words);
	CHECK_FALSE( read.isList );
	CHECK( read.row == "done, Enter" );
	CHECK( read.uses.empty() );
	CHECK( About(read) == std::vector<std::string>{"He goes.", "You too."} );
	CHECK( Said(read.values) == About(read) );
}

TEST_CASE( "A name can stand between square brackets as well, or say nothing", "[layer][read]" ) {
	using Texts = std::vector<std::string>;
	const auto Named = [](Picture picture, const std::string &name) {
		std::ranges::find(picture.texts, "Calico Doubt", &Picture::Text::text)->text = name;
		return picture;
	};
	const Read menu(Named(Kept("main menu", "opened"), "[Calico]"), Words);
	CHECK( menu.row.empty() );
	CHECK( std::ranges::count(Said(menu.values), "ship: [Calico]") == 1 );
	CHECK( Read(Named(Mine(), "[Calico]"), Words).row == "[Calico]" );
	CHECK( Said(Read(Named(Kept("shipyard", "down"), "[Calico]"), Words).aside) == Texts{"[Calico]"} );
	// Of this one the game draws nothing, for an underscore only marks the letter after it.
	CHECK( Read(Named(Mine(), "_"), Words).row == "nothing chosen" );
	CHECK( Said(Read(Named(Kept("shipyard", "down"), "_"), Words).aside) == Texts{"Your ships, nothing chosen"} );
}

TEST_CASE( "What is typed stands where the caret is", "[layer][read]" ) {
	const Read empty = Naming("");
	CHECK( empty.input == "" );
	CHECK( empty.row == "Field: empty" );
	CHECK( empty.button == "Buy" );
	CHECK_FALSE( empty.isList );
	// The game goes through the buttons itself.
	CHECK( empty.Things().empty() );
	CHECK( empty.buttons.size() == 3 );
	CHECK( About(empty).front().starts_with("Enter a name for your brand new Shuttle!") );
	const Read ship = Naming("The Rich");
	CHECK( ship.input == "The Rich" );
	CHECK( ship.row == "Field: The Rich" );
	CHECK( Said(ship.values) == Said(empty.values) );
	CHECK_FALSE( Read(Kept("sets of keys", "opened"), Words).input );
}

TEST_CASE( "The last sign that was typed has a name, also where a screen reader leaves it out", "[layer][read]" ) {
	for(const auto &[text, sign] : {std::pair("h", "h"), std::pair("The R", "capital R"), std::pair("The ", "space"),
			std::pair("Mr.", "period"), std::pair("Go!", "exclamation mark"), std::pair("No 1", "1")})
		CHECK( Naming(text).sign == sign );
}

TEST_CASE( "Of two fields the one with the caret is the row, and each has its name", "[layer][read]" ) {
	using Texts = std::vector<std::string>;
	const Read none(Names("", ""), Words);
	CHECK( none.row == "First name: empty" );
	CHECK( none.uses == Texts{"ok, Enter"} );
	CHECK( About(none) == Texts{"Who are you?"} );
	Picture both = Names("Ann", "Smith");
	CHECK( Read(both, Words).row == "First name: Ann" );
	CHECK( Said(Read(both, Words).values) == Texts{"Who are you?", "Last name: Smith"} );
	both.areas.back().x = 400.;
	CHECK( Read(both, Words).row == "Last name: Smith" );
	CHECK( Said(Read(both, Words).values) == Texts{"Who are you?", "First name: Ann"} );
}

TEST_CASE( "What a planet or a ship answers is what the screen is about", "[layer][read]" ) {
	using Texts = std::vector<std::string>;
	const Read planet(Kept("hailing a planet", "opened"), Words);
	CHECK( About(planet) == Texts{"Republic planet \"New Boston\": You are cleared to land, Calico Doubt."} );
	CHECK( Said(planet.Things()) == Texts{"Done, D", "Pay Landing Fee, P, unavailable", "Demand Tribute, T"} );
	const Read ship(Kept("hailing a ship", "opened"), Words);
	CHECK( Said(ship.Things()) == Texts{"Done, D", "Ask For Help, H, unavailable"} );
}

TEST_CASE( "Two things at the same height are told apart by their labels", "[layer][read]" ) {
	Picture picture;
	picture.texts = {{0., 0., 1., "hull:"}, {50., 0., 1., "600"}, {200., 0., 1., "cost:"}, {250., 0., 1., "4,000"}};
	CHECK( Said(Read(picture, Words).values) == std::vector<std::string>{"hull: 600", "cost: 4,000"} );
	// A title with nothing under it is said as well.
	picture.texts.push_back({0., 50., 1., "Systems"});
	picture.areas = {{{0., -20., 300., 1.}, "medium"}, {{0., 60., 100., 1.}, "medium"}};
	CHECK( Said(Read(picture, Words).values).back() == "Systems" );
}
// #endregion unit tests



} // test namespace
