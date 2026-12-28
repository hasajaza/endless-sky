/* test_reader.cpp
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
#include "../../../../source/layer/Reader.h"

// ... and any system includes needed for the test file.
#include "../../../../source/Point.h"
#include "screens.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <utility>
#include <vector>

namespace { // test namespace

// #region mock data
// What is said of a picture once it stands there, all at once.
std::string Shown(Reader &reader, const Read &now)
{
	std::string said;
	for(int i = 0; i < 4; ++i)
	{
		const std::string text = reader.Step(now);
		CHECK( (said.empty() || text.empty()) );
		said += text;
	}
	return said;
}

std::string Shown(Reader &reader, const Picture &picture)
{
	return Shown(reader, Read(picture, Words));
}

// What is said once the game got a key and this came of it. The first picture after a key is from before it.
std::string Answered(Reader &reader, const Read &before, const Read &after)
{
	reader.Ask("Nothing.");
	CHECK( reader.Step(before).empty() );
	CHECK( reader.Step(after).empty() );
	return reader.Step(after);
}

std::string Answered(Reader &reader, const Picture &before, const Picture &after)
{
	return Answered(reader, Read(before, Words), Read(after, Words));
}

// A screen with nothing on it but these buttons.
Read Buttons(const std::vector<std::string> &labels)
{
	Picture picture;
	for(const std::string &label : labels)
		picture.buttons.push_back({{}, label, static_cast<char>(std::tolower(label.front()))});
	return {picture, Words};
}

// Go on to the last value.
std::string Last(Reader &reader, const Picture &picture)
{
	const Read now(picture, Words);
	std::string text;
	for(std::string next = reader.Value(now, true); !next.empty(); next = reader.Value(now, true))
		text = next;
	return text;
}

// Where that stands which was said last.
Point At(const Reader &reader, const Read &now)
{
	const Picture::Place *place = reader.Place(now);
	return place ? Point(place->x, place->y) : Point();
}

// A list with one row, the chosen one, and texts beside it. What is empty is not drawn.
Picture Goods(const std::string &name, const std::string &price, const std::string &hold,
	const std::string &beside = {}, const std::string &below = {})
{
	Picture picture;
	picture.texts = {{0., 0., 1., "Commodity"}, {100., 0., 1., "Price"}, {200., 0., 1., "In Hold"}, {0., 30., 1., name},
		{100., 30., 1., price}, {200., 30., 1., hold}, {400., 0., 1., beside}, {400., 90., 1., below}};
	erase_if(picture.texts, [](const Picture::Text &text) { return text.text.empty(); });
	picture.areas = {{{0., 20., 300., 1.}, "medium"}, {{0., 28., 300., 20.}, "faint"}};
	return picture;
}
// A question with a field, in which this was typed, and the buttons of a dialog.
Picture Question(const std::string &typed, bool isRight)
{
	Picture picture;
	picture.texts = {{0., 0., .5, "Which one?\nType its name.\n"}};
	if(!typed.empty())
		picture.texts.push_back({5., 60., .75, typed});
	picture.areas = {{{0., 58., 230., 20.}, "faint"}, {{100., 60., 1., 16.}, "medium"}};
	picture.buttons = {{{}, "OK", '\0', isRight, true}, {{}, "Cancel"}};
	return picture;
}

// A story with the answers under it; the first is chosen, or this one.
Picture Story(const std::vector<std::string> &story, const std::vector<std::string> &answers, std::size_t chosen = 0)
{
	Picture picture;
	double y = 0.;
	for(const std::string &text : story)
		picture.texts.push_back({20., y += 100., .5, text});
	for(std::size_t i = 0; i < answers.size(); ++i)
	{
		y += 25.;
		picture.texts.push_back({5., y, .25, std::to_string(i + 1) + ':'});
		picture.texts.push_back({20., y, .75, answers[i]});
		if(i == chosen)
			picture.areas = {{{0., y - 3., 570., 25.}, "faint"}};
	}
	return picture;
}
// #endregion mock data



// #region unit tests
TEST_CASE( "A screen says its name, its title and the chosen row, and then only what is new", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	CHECK( Shown(reader, Kept("settings", "opened")) == "Preferences. Settings. Display. Main zoom factor, 100" );
	CHECK( reader.Step(Read(Kept("settings", "opened"), Words)).empty() );
	CHECK( Shown(reader, Kept("settings", "down")) == "View zoom factor, 100" );
	CHECK( Shown(reader, Kept("settings 2", "opened")) == "Flagship Behavior. Control ship with mouse, off" );
	CHECK( Shown(reader, Kept("volumes", "opened")) == "Audio. Music, 100 percent" );
}

TEST_CASE( "A screen that comes back says itself again, and the player is where she was", "[layer][reader]" ) {
	const Read volumes(Kept("volumes", "opened"), Words);
	Reader reader;
	reader.Open("Preferences");
	CHECK( Shown(reader, Kept("volumes", "opened")) == "Preferences. Audio. Music, 100 percent" );
	reader.Go(volumes, true);
	reader.Open("Preferences");
	CHECK( Shown(reader, volumes) == "Preferences. Audio. UI, 100 percent" );
}

TEST_CASE( "What a screen shows only after a moment comes with it", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Trading");
	const Read bare(Goods("Food", "307", "1"), Words);
	CHECK( reader.Step(bare).empty() );
	CHECK( reader.Step(bare).empty() );
	const Picture full = Goods("Food", "307", "1", "To eat.");
	CHECK( Shown(reader, full) == "Trading. Food, Price 307, In Hold 1" );
}

TEST_CASE( "A page that is not finished yet is not said", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	Shown(reader, Kept("volumes", "opened"));
	Picture unfinished = Kept("settings", "opened");
	unfinished.areas.clear();
	CHECK( reader.Step(Read(unfinished, Words)).empty() );
	CHECK( Shown(reader, Kept("settings", "opened")) == "Settings. Display. Main zoom factor, 100" );
}

TEST_CASE( "Of an empty list only the title is said, and what is outside comes with the arrows", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	Picture empty = Kept("plugins", "opened");
	erase_if(empty.areas, [](const Picture::Area &area) { return area.height == 20.; });
	CHECK( Shown(reader, empty) == "Preferences. Plugins. Installed Plugins:" );
	CHECK( reader.Go(Read(empty, Words), true) == "Master volume, 13 percent" );
	// The same bar is the last one here, but this is another page.
	CHECK( Shown(reader, Kept("volumes", "opened")) == "Audio. Music, 100 percent" );
}

TEST_CASE( "A row that changes is said again, with what comes up beside it", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	Picture picture = Kept("controls", "opened");
	Shown(reader, picture);
	for(Picture::Text &text : picture.texts)
		if(text.text == "W")
			text = {-31., text.y, text.brightness, "Up"};
	picture.texts.push_back({40., 157., 1., "(Unsaved control changes)"});
	CHECK( Shown(reader, picture) == "Forward thrust, Up. (Unsaved control changes)" );
	CHECK( Shown(reader, picture).empty() );
	const std::vector<Read::Value> values = Read(picture, Words).values;
	CHECK( std::ranges::count(values, "(Unsaved control changes)", &Read::Value::text) == 1 );
}

TEST_CASE( "A text that takes the place of another is not said by itself", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	Picture picture = Kept("plugins", "opened");
	Shown(reader, picture);
	for(Picture::Text &text : picture.texts)
		if(text.text.starts_with("Version"))
			text.text = "Another description.";
	CHECK( Shown(reader, picture).empty() );
}

TEST_CASE( "What comes up with another row waits until it is asked for", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	Shown(reader, Goods("Food", "307", "1"));
	CHECK( Shown(reader, Goods("Metal", "471", "4", "Sold here.")) == "Metal, Price 471, In Hold 4" );
	const Read full(Goods("Metal", "471", "4", "Sold here.", "You are full."), Words);
	CHECK( reader.Step(full) == "You are full." );
	const std::vector<std::string> values = {"Price 471", "In Hold 4", "Sold here.", "You are full.", ""};
	for(const std::string &value : values)
		CHECK( reader.Value(full, true) == value );
}

TEST_CASE( "The values are walked to the end, and back to the whole row", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	Shown(reader, Kept("settings", "opened"));
	const Read settings(Kept("settings", "opened"), Words);
	CHECK( reader.Value(settings, false).empty() );
	CHECK( reader.Value(settings, true) == "100" );
	const std::string hint = "Additional info. Press 'x' over a setting to reset it to its default value.";
	CHECK( reader.Value(settings, true) == hint );
	CHECK( reader.Value(settings, true) == "Master volume, 13 percent" );
	CHECK( reader.Value(settings, false) == hint );
	CHECK( reader.Value(settings, false) == "100" );
	CHECK( reader.Value(settings, false) == "Main zoom factor, 100" );
	CHECK( reader.Value(settings, false).empty() );
	// The answers to the keys were all there is to say.
	CHECK( Shown(reader, Kept("settings", "opened")).empty() );
}

TEST_CASE( "After the values come the buttons, and then nothing", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	const Picture settings = Kept("settings", "opened");
	Shown(reader, settings);
	CHECK( Last(reader, settings) == "Back to Menu..., B" );
	CHECK( reader.Value(Read(settings, Words), true).empty() );
	// That one of them changes is only news if nothing else came of a key.
	Picture other = settings;
	other.buttons.back().isActive = false;
	CHECK( Shown(reader, other).empty() );
	CHECK( Answered(reader, other, settings) == "Back to Menu..., B" );
	CHECK( Answered(reader, settings, settings) == "Nothing." );
}

TEST_CASE( "A value of the row stays for the next one, also after one that has none", "[layer][reader]" ) {
	const Read food(Goods("Food", "307", "1"), Words);
	Reader reader;
	reader.Open("Trading");
	Shown(reader, Goods("Food", "307", "1"));
	reader.Value(food, true);
	CHECK( reader.Value(food, true) == "In Hold 1" );
	CHECK( Shown(reader, Goods("Metal", "471", "4")) == "Metal, In Hold 4" );
	CHECK( Shown(reader, Goods("Water", "20", "")) == "Water" );
	CHECK( Shown(reader, Goods("Food", "307", "1")) == "Food, In Hold 1" );
	// What a key changes is said whole, and so is the screen when it comes back.
	CHECK( Shown(reader, Goods("Food", "307", "2")) == "Food, Price 307, In Hold 2" );
	reader.Open("Trading");
	CHECK( Shown(reader, Goods("Food", "307", "2")) == "Trading. Food, Price 307, In Hold 2" );
	// Back from where there is none is the whole row again, and then nothing stays.
	Shown(reader, Goods("Water", "20", ""));
	CHECK( reader.Value(Read(Goods("Water", "20", ""), Words), false) == "Water, Price 20" );
	CHECK( Shown(reader, Goods("Metal", "471", "4")) == "Metal, Price 471, In Hold 4" );
}

TEST_CASE( "Of what a key changes only that is said", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	const Picture one = Goods("Food", "307", "1", "free: 45");
	const Picture two = Goods("Food", "307", "2", "free: 44");
	Shown(reader, one);
	CHECK( Answered(reader, one, two) == "Food, In Hold 2. free: 44" );
	// What is gone can only be heard from the whole row.
	const Picture none = Goods("Food", "307", "", "free: 46");
	CHECK( Answered(reader, two, none) == "Food, Price 307. free: 46" );
	// Another good was sold: of this one nothing changed.
	CHECK( Answered(reader, none, Goods("Food", "307", "", "free: 48")) == "free: 48" );
}

TEST_CASE( "A value stays from one article to the next, and over to her own ship", "[layer][reader]" ) {
	const Picture shuttle = Kept("shipyard", "down");
	Picture mine = shuttle;
	for(Picture::List &list : mine.lists)
		list.isChosen = !list.isChosen;
	Reader reader;
	reader.Open("Shipyard");
	CHECK( Shown(reader, Kept("shipyard", "opened")) == "Shipyard. Articles. nothing chosen" );
	reader.Move(true);
	CHECK( Shown(reader, shuttle) == "Transport, 1. Shuttle" );
	const Read now(shuttle, Words);
	while(reader.Value(now, true) != "cost: 338,000") {}
	reader.Move(true);
	CHECK( Shown(reader, mine) == "Your Ships: Calico Doubt, cost (99%): 333,732" );
	// It is about the article also if the next one costs the same.
	Picture other = shuttle;
	std::ranges::find(other.texts, "Shuttle", &Picture::Text::text)->text = "Skiff";
	reader.Move(true);
	CHECK( Shown(reader, shuttle) == "Transport, 1. Shuttle, cost: 338,000" );
	reader.Move(true);
	CHECK( Shown(reader, other) == "Skiff, cost: 338,000" );
}

TEST_CASE( "How many articles a kind has is said with its name, and not when only that changes", "[layer][reader]" ) {
	const Picture guns = Kept("outfitter", "down");
	Reader reader;
	reader.Open("Outfitter");
	CHECK( Shown(reader, guns) == "Outfitter. Guns, 1. Energy Blaster, in storage: 2" );
	CHECK( reader.Where(Read(guns, Words)).starts_with("Outfitter. Guns, 1. Energy Blaster") );
	Picture fewer = guns;
	std::ranges::find(fewer.texts, "1", &Picture::Text::text)->text = "0";
	CHECK( Shown(reader, fewer).empty() );
}

TEST_CASE( "What was found while another screen lay over it is another article", "[layer][reader]" ) {
	Picture found = Kept("shipyard", "down");
	Reader reader;
	reader.Open("Shipyard");
	Shown(reader, found);
	for(const auto &[before, after] : {std::pair("Shuttle", "Skiff"), std::pair("338,000", "9,000")})
		std::ranges::find(found.texts, before, &Picture::Text::text)->text = after;
	reader.Open("Shipyard");
	CHECK( Shown(reader, found) == "Shipyard. Transport, 1. Skiff" );
}

TEST_CASE( "When an article goes from the list, what else the key has changed is still said", "[layer][reader]" ) {
	const Picture before = Kept("shipyard", "down");
	// Nothing is left that the player can pay.
	Picture after = Kept("shipyard", "opened");
	std::ranges::find(after.texts, "4.880M credits", &Picture::Text::text)->text = "9 credits";
	for(Picture::Text &text : after.texts)
		if(text.text == "Calico Doubt" && text.isChosen)
			text.text = "Echo Marquis";
	Reader reader;
	reader.Open("Shipyard");
	Shown(reader, before);
	CHECK( Answered(reader, before, after) == "Articles. nothing chosen. You have: 9 credits. Echo Marquis" );
	// With another list nothing has changed.
	Picture next = after;
	for(Picture::List &list : next.lists)
		list.isChosen = !list.isChosen;
	reader.Ask("Nothing.");
	CHECK( Shown(reader, next) == "Your Ships: Echo Marquis" );
}

TEST_CASE( "Another article is said also when it came with an arrow among her ships", "[layer][reader]" ) {
	Picture picture = Kept("outfitter", "down");
	for(Picture::List &list : picture.lists)
		list.isChosen = !list.isChosen;
	const auto Change = [&picture](const std::string &before, const std::string &after) {
		for(Picture::Text &text : picture.texts)
			if(text.isChosen && text.text == before)
				text.text = after;
	};
	Reader reader;
	reader.Open("Outfitter");
	Shown(reader, picture);
	// How many the next ship has is not another article.
	Change("Calico Doubt", "Echo Marquis");
	Change("in storage: 2", "installed: 1");
	reader.Move(true);
	CHECK( Shown(reader, picture) == "Echo Marquis" );
	Change("Echo Marquis", "Late Test");
	Change("Energy Blaster", "Javelin");
	reader.Move(true);
	CHECK( Shown(reader, picture) == "Late Test. Javelin, installed: 1" );
}

TEST_CASE( "A clock that runs is no news, whatever a key does", "[layer][reader]" ) {
	const auto At = [](const std::string &time, const std::string &cargo) {
		Picture picture = Kept("player information", "down");
		std::ranges::find(picture.texts, "0s", &Picture::Text::text)->text = time;
		std::ranges::find(picture.texts, "40/85 tons", &Picture::Text::text)->text = cargo;
		return picture;
	};
	Reader reader;
	reader.Open({});
	for(const std::string time : {"0s", "1s", "2s"})
		Shown(reader, At(time, "40/85 tons"));
	CHECK( Answered(reader, At("2s", "40/85 tons"), At("3s", "40/65 tons")) == "fleet cargo: 40/65 tons" );
	reader.Open({});
	const std::string ship = "Calico Doubt, flagship, Star Barge, Rutilicus, shields 100%, hull 100%, fuel 300, crew 1";
	CHECK( Shown(reader, At("9s", "40/65 tons")) == "Player Info. Your ships, 4. " + ship );
}

TEST_CASE( "A row that a key moved says where it stands now", "[layer][reader]" ) {
	Picture picture = Kept("player information", "down");
	Reader reader;
	reader.Open({});
	Shown(reader, picture);
	CHECK( reader.Where(Read(picture, Words)).ends_with("crew 1. 1 of 4") );
	// It goes down past the ship under it.
	const double height = 20.;
	for(Picture::Text &text : picture.texts)
		if(text.x >= -240. && (text.y == -255. || text.y == -235.))
			text.y = text.y == -255. ? -255. + height : -255.;
	std::ranges::find(picture.areas, "dimmer", &Picture::Area::color)->y += height;
	picture.lists.front().count.number = 2;
	reader.Move(true);
	CHECK( Shown(reader, picture) == "Calico Doubt, flagship. 2 of 4" );
}

TEST_CASE( "The next row can have the same text at the same place, where a list scrolls", "[layer][reader]" ) {
	Picture log = Kept("message log", "opened");
	Reader reader;
	reader.Open("Message log");
	const std::string newest = "(Response to your hail) Republic planet \"New Boston\": "
		"You are cleared to land, Calico Doubt.";
	CHECK( Shown(reader, log) == "Message log. " + newest );
	log.lists.front().count.number = 32;
	reader.Move(true);
	CHECK( Shown(reader, log) == newest + " 32 of 33" );
	CHECK( Shown(reader, log).empty() );
	// So can the first one, which another key goes to at once.
	log.lists.front().count.number = 1;
	reader.Move(false);
	CHECK( Shown(reader, log) == newest + " 1 of 33" );
}

TEST_CASE( "What a key changes beside the list is said once, also if that value was said last", "[layer][reader]" ) {
	const Picture before = Kept("message log", "opened");
	Picture after = before;
	std::ranges::find(after.sprites, "ui/unchecked", &Picture::Sprite::name)->name = "ui/checked";
	Reader reader;
	reader.Open("Message log");
	Shown(reader, before);
	CHECK( reader.Value(Read(before, Words), true) == "Hide less important messages, off, I" );
	CHECK( Answered(reader, before, after) == "Hide less important messages, on, I" );
	// The message that was chosen is hidden now, and another one has taken its place.
	Reader other;
	other.Open("Message log");
	Shown(other, before);
	other.Value(Read(before, Words), true);
	std::ranges::find(after.texts, true, &Picture::Text::isChosen)->text = "Landing.";
	CHECK( Answered(other, before, after) == "Landing. Hide less important messages, on, I" );
}

TEST_CASE( "After a message of the game a key is not said to do nothing", "[layer][reader]" ) {
	const Read fleet(Kept("player information", "down"), Words);
	Reader reader;
	reader.Open({});
	Shown(reader, fleet);
	reader.Ask("Nothing.");
	std::string said;
	for(int i = 0; i < 4; ++i)
		said += reader.Step(fleet, true);
	CHECK( said.empty() );
	CHECK( Answered(reader, fleet, fleet) == "Nothing." );
}

TEST_CASE( "A value stays from ship to ship, but not for what is aboard", "[layer][reader]" ) {
	const Picture first = Kept("ship information", "opened");
	Picture second = first;
	std::ranges::find(second.texts, "Calico Doubt", &Picture::Text::text)->text = "Fuzzy Sir";
	std::ranges::find(second.texts, "333,732", &Picture::Text::text)->text = "442,000";
	Reader reader;
	reader.Open({});
	CHECK( Shown(reader, first) == "Ship Info. ship: Calico Doubt" );
	const Read now(first, Words);
	while(reader.Value(now, true) != "cost (99%): 333,732") {}
	reader.Move(true);
	CHECK( Shown(reader, second) == "ship: Fuzzy Sir, cost (99%): 442,000" );
	reader.Move(true);
	CHECK( Shown(reader, first) == "ship: Calico Doubt, cost (99%): 333,732" );
	reader.Move(true);
	CHECK( Shown(reader, Kept("ship information", "down")) == "Systems. Hyperdrive, 1" );
}

TEST_CASE( "What a key changes at her ship is said also while the articles have the keys", "[layer][reader]" ) {
	const Picture before = Kept("shipyard", "down");
	Picture after = before;
	const auto icon = std::ranges::find(before.sprites, "ui/icon selected", &Picture::Sprite::name);
	REQUIRE( icon != before.sprites.end() );
	after.sprites.push_back({{icon->x + 10., icon->y + 10., 9., 9.}, "ui/error", "ships"});
	Reader reader;
	reader.Open("Shipyard");
	Shown(reader, before);
	CHECK( Answered(reader, before, after) == "Calico Doubt, cannot fly" );
	// There the game explains it, until something else is said.
	const Read now(after, Words);
	CHECK( At(reader, now) == Point(icon->x, icon->y) );
	reader.Where(now);
	CHECK( At(reader, now) == Point(now.place.x, now.place.y) );
	CHECK( Shown(reader, after).empty() );
}

TEST_CASE( "What is added to a row is said with it, also when the same key changes the rest", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	const Picture both = Goods("Jump", "", "K, used twice");
	Shown(reader, both);
	Read now(Goods("Jump", "", "K"), Words);
	now.AddToRow("waiting");
	CHECK( Answered(reader, Read(both, Words), now) == "Jump, waiting, K" );
	CHECK( Answered(reader, now, Read(both, Words)) == "Jump, K, used twice" );
}

TEST_CASE( "What the game tells in words comes first, and of the numbers only the one followed", "[layer][reader]" ) {
	const Picture start = Kept("boarding", "opened");
	const auto isOdds = [](const Picture::Text &text) { return text.y == 0. && text.text.ends_with('%'); };
	REQUIRE( std::ranges::count_if(start.texts, isOdds) == 1 );
	// The messages scroll in a part of the screen by themselves, so that they stand anywhere.
	const auto After = [&start, &isOdds](const std::string &messages, const std::string &odds) {
		Picture picture = start;
		std::ranges::find_if(picture.texts, isOdds)->text = odds;
		picture.texts.push_back({45., 0., .75, messages, true, {}, false, {}, 1000});
		return picture;
	};
	const std::string first = "The airlock blasts open. Combat has begun!\n"
		"(It will end if you both choose to \"defend.\")";
	const Picture begun = After(first, "50.0%");
	const Picture round = After(first + "\nThey attack. You lose 1 crew.", "0.2%");
	Reader reader;
	reader.Open("Boarding");
	Shown(reader, start);
	CHECK( Answered(reader, start, begun) == first );
	CHECK( Answered(reader, begun, round) == "They attack. You lose 1 crew." );
	// The one that was said last is followed.
	Reader other;
	other.Open("Boarding");
	Shown(other, begun);
	const Read now(begun, Words);
	for(std::string said; !said.starts_with("survival odds"); )
	{
		said = other.Value(now, true);
		REQUIRE( !said.empty() );
	}
	CHECK( Answered(other, begun, round) == "They attack. You lose 1 crew. survival odds (defending): 0.2%" );
}

TEST_CASE( "A key can change another button than the one where the player is", "[layer][reader]" ) {
	Picture log = Kept("message log", "opened");
	// Without messages there is no list, so the arrows go through the buttons.
	erase_if(log.texts, [](const Picture::Text &text) { return text.list.has_value(); });
	log.areas.clear();
	log.lists.clear();
	Picture filtered = log;
	std::ranges::find(filtered.sprites, "ui/unchecked", &Picture::Sprite::name)->name = "ui/checked";
	Reader reader;
	reader.Open("Message log");
	CHECK( Shown(reader, log) == "Message log. Hide less important messages, off, I" );
	CHECK( reader.Go(Read(log, Words), true) == "Clear, C" );
	CHECK( Answered(reader, log, filtered) == "Hide less important messages, on, I" );
	CHECK( Answered(reader, filtered, filtered) == "Nothing." );
}

TEST_CASE( "A key that changes nothing is said to do nothing, once", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	const Picture food = Goods("Food", "307", "1", "free: 45");
	Shown(reader, food);
	CHECK( Answered(reader, food, food) == "Nothing." );
	CHECK( Shown(reader, food).empty() );
	// Another screen came of it.
	reader.Ask("Nothing.");
	reader.Open("Bank");
	CHECK( Shown(reader, food) == "Bank. Food, Price 307, In Hold 1" );
}

TEST_CASE( "A screen that comes back says what has changed beside it", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Bank");
	Shown(reader, Goods("Debt", "307", "1", "5,000 credits"));
	reader.Open("Bank");
	const std::string paid = "Bank. Debt, Price 207, In Hold 1. 4,900 credits";
	CHECK( Shown(reader, Goods("Debt", "207", "1", "4,900 credits")) == paid );
	reader.Open("Bank");
	CHECK( Shown(reader, Goods("Debt", "207", "1", "4,900 credits")) == "Bank. Debt, Price 207, In Hold 1" );
}

TEST_CASE( "Of a screen with only texts the first is said, and the arrows take what is under it", "[layer][reader]" ) {
	Picture port;
	port.texts = {{0., 0., 1., "News:"}, {0., 20., 1., "It rains."}, {0., 90., 1., "A large tent."}};
	Picture planet;
	planet.buttons = {{{}, "_Trading", 't'}, {{}, "_Bank", 'b'}};
	const Read now(port, Words, {&planet});
	Reader reader;
	reader.Open("Spaceport");
	CHECK( Shown(reader, now) == "Spaceport. News: It rains." );
	// The quote explains it, for nothing is chosen here.
	CHECK( reader.Place(now) == &now.values.front().place );
	CHECK( reader.Value(now, true) == "News: It rains." );
	CHECK( reader.Value(now, true) == "A large tent." );
	// The keys of its buttons are elsewhere.
	CHECK( reader.Where(now) == "Spaceport" );
	CHECK( reader.Go(now, true) == "Trading, T" );
	CHECK( reader.Where(now) == "Spaceport. Trading, T" );
	port.texts[1].text = "It is dry.";
	CHECK( Answered(reader, now, Read(port, Words, {&planet})) == "News: It is dry." );
}

TEST_CASE( "What a screen is about is said once, when the player comes there", "[layer][reader]" ) {
	Picture planet;
	planet.texts = {{0., 90., 1., "Most of the land is wet."}};
	planet.buttons = {{{}, "_Trading", 't'}, {{}, "_Bank", 'b'}};
	const Read now(planet, Words);
	Reader reader;
	reader.Open("New Boston");
	CHECK( Shown(reader, now) == "New Boston. Most of the land is wet.\nTrading, T" );
	CHECK( reader.Value(now, true) == "Most of the land is wet." );
	CHECK( reader.Value(now, false) == "Trading, T" );
	reader.Open("New Boston");
	CHECK( Shown(reader, now) == "New Boston. Trading, T" );
}

TEST_CASE( "A story is said whole, and the values go through its paragraphs", "[layer][reader]" ) {
	const std::string first = "It rains.\nYou wait.\n";
	const Picture picture = Story({first}, {"Wait.", "Leave."});
	const Read now(picture, Words);
	Reader reader;
	reader.Open("Conversation");
	CHECK( Shown(reader, now) == "Conversation. It rains.\nYou wait.\n1: Wait." );
	CHECK( reader.Where(now) == "Conversation. 1: Wait. 2: Leave." );
	CHECK( reader.Value(now, true) == "It rains." );
	CHECK( reader.Value(now, true) == "You wait." );
	CHECK( reader.Value(now, true).empty() );
	CHECK( reader.Value(now, false) == "It rains." );
	CHECK( reader.Value(now, false) == "1: Wait." );
	CHECK( reader.Value(now, false).empty() );
	CHECK( reader.Value(now, true) == "It rains." );
	// Another answer is said whole, and the place in the story stays.
	reader.Move(true);
	CHECK( Shown(reader, Story({first}, {"Wait.", "Leave."}, 1)) == "2: Leave." );
	CHECK( reader.Value(now, true) == "You wait." );
	// When the map has been open it is not told again.
	reader.Open("Conversation");
	CHECK( Shown(reader, now) == "Conversation. 1: Wait." );
}

TEST_CASE( "A text that has become shorter is gone back through from its end", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	CHECK( Last(reader, Goods("Food", "307", "1", "One.\nTwo.\nThree.")) == "Three." );
	const Read now(Goods("Food", "307", "1", "One.\nTwo."), Words);
	CHECK( reader.Value(now, false) == "One." );
	CHECK( reader.Value(now, false) == "In Hold 1" );
}

TEST_CASE( "After an answer the story goes on, without that answer", "[layer][reader]" ) {
	const Picture before = Story({"It rains."}, {"Wait.", "Leave."});
	Reader reader;
	reader.Open("Conversation");
	Shown(reader, before);
	const Picture after = Story({"It rains.", "Wait.", "You wait.\nNobody comes."}, {"Wait.", "Leave."});
	CHECK( Answered(reader, before, after) == "You wait.\nNobody comes.\n1: Wait." );
	const Read now(after, Words);
	CHECK( reader.Value(now, true) == "You wait." );
	CHECK( reader.Value(now, true) == "Nobody comes." );
	CHECK( reader.Value(now, true).empty() );
	for(const std::string text : {"You wait.", "Wait.", "It rains.", "1: Wait."})
		CHECK( reader.Value(now, false) == text );
}

TEST_CASE( "What is said once more in a story is new, and so is an answer given by its number", "[layer][reader]" ) {
	const Picture before = Story({"It rains."}, {"Wait.", "Leave."});
	Reader reader;
	reader.Open("Conversation");
	Shown(reader, before);
	const Picture again = Story({"It rains.", "Leave.", "It rains."}, {"Wait.", "Leave."});
	CHECK( Answered(reader, before, again) == "Leave.\nIt rains.\n1: Wait." );
	// Before what is new lies the rest.
	CHECK( reader.Value(Read(again, Words), false) == "It rains." );
	// Who echoes her is told as well.
	const Picture echo = Story({"It rains.", "Wait.", "Wait."}, {"Leave."});
	Reader other;
	other.Open("Conversation");
	Shown(other, before);
	CHECK( Answered(other, before, echo) == "Wait.\n1: Leave." );
}

TEST_CASE( "What is typed is said sign by sign, and any other change whole", "[layer][reader]" ) {
	struct Typed {
		std::string text;
		bool isRight;
		std::string said;
	};
	const std::vector<Typed> all = {{"J", false, "capital J"}, {"Jo", true, "o. OK"},
		{"Jo ", false, "space. OK, unavailable"}, {"Jo ", false, "Nothing."}, {"Jo", true, "space. OK"},
		{"Bob", true, "Field: Bob"}, {"Bobby", true, "Field: Bobby"},
		{"", false, "Field: empty. OK, unavailable"}, {"B", false, "capital B"}, {"", false, "capital B"}};
	Reader reader;
	reader.Open("");
	Picture last = Question("", false);
	CHECK( Shown(reader, last) == "Which one?\nType its name.\nField: empty. OK, unavailable" );
	for(const auto &[typed, isRight, said] : all)
	{
		const Picture before = std::exchange(last, Question(typed, isRight));
		CHECK( Answered(reader, before, last) == said );
	}
}

TEST_CASE( "After each sign what stands there is one key away, and so is the question", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	const Picture none = Question("", false);
	const Picture one = Question("B", false);
	const Picture two = Question("Bo", false);
	Shown(reader, none);
	CHECK( reader.Value(Read(none, Words), true) == "Which one?" );
	CHECK( reader.Value(Read(none, Words), false) == "Field: empty. OK, unavailable" );
	CHECK( Shown(reader, none).empty() );
	CHECK( reader.Value(Read(none, Words), false).empty() );
	Answered(reader, none, one);
	CHECK( reader.Value(Read(one, Words), false) == "Field: B. OK, unavailable" );
	Answered(reader, one, two);
	CHECK( reader.Value(Read(two, Words), true) == "Which one?" );
}

TEST_CASE( "Another field is said, and not what was typed in the one before it", "[layer][reader]" ) {
	Picture picture;
	picture.texts = {{0., 0., .5, "Who are you?"}, {0., 60., .25, "First:"}, {200., 60., .25, "Last:"},
		{55., 60., .75, "Ann"}};
	picture.areas = {{{50., 58., 100., 20.}, "faint"}, {{250., 58., 100., 20.}, "dark"}, {{90., 60., 1., 16.}, "dim"}};
	Reader reader;
	reader.Open("");
	CHECK( Shown(reader, picture) == "Who are you?\nFirst: Ann" );
	Picture other = picture;
	other.areas.back().x = 260.;
	CHECK( Answered(reader, picture, other) == "Last: empty" );
	CHECK( Answered(reader, other, picture) == "First: Ann" );
}

TEST_CASE( "In a dialog the values are the question, and before them what stands there now", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	const Read now(Question("Jo", true), Words);
	Shown(reader, now);
	CHECK( reader.Value(now, false) == "Field: Jo. OK" );
	CHECK( reader.Value(now, true) == "Which one?" );
	CHECK( reader.Value(now, true) == "Type its name." );
	CHECK( reader.Value(now, true).empty() );
	CHECK( reader.Where(now) == "Which one?\nType its name. Field: Jo. OK, chosen. Cancel" );
	CHECK( reader.Go(now, true).empty() );
	// Back from another screen it is asked again, for it has no other name.
	reader.Open("");
	CHECK( Shown(reader, now) == "Which one?\nType its name.\nField: Jo. OK" );
}

TEST_CASE( "Another answer to a hail is said, and a button only if it changes", "[layer][reader]" ) {
	Picture before = Kept("hailing a planet", "opened");
	Reader reader;
	reader.Open("Hail");
	const std::string planet = "Republic planet \"New Boston\": ";
	CHECK( Shown(reader, before) == "Hail. " + planet + "You are cleared to land, Calico Doubt.\nDone, D" );
	Picture after = before;
	after.texts.back().text = "No.";
	CHECK( Answered(reader, before, after) == planet + "No." );
	before = after;
	after.texts.back().text = "Yes.";
	after.buttons.front().isActive = false;
	CHECK( Answered(reader, before, after) == planet + "Yes.\nDone, D, unavailable" );
	// With another text it is still the same button.
	reader.Go(Read(after, Words), true);
	before = after;
	std::ranges::find(after.texts, "_Pay Landing Fee", &Picture::Text::text)->text = "_Pay _Bribe";
	after.buttons[1].label = "_Pay _Bribe";
	after.buttons[1].isActive = true;
	CHECK( Answered(reader, before, after) == "Pay Bribe, P" );
}

TEST_CASE( "What changes under a screen by itself is told in another way", "[layer][reader]" ) {
	const Picture food = Goods("Food", "307", "1", "free: 45");
	Picture flight;
	flight.texts = {{0., 500., 1., "5,000 credits"}};
	const Read before(food, Words, {&flight});
	flight.texts = {{0., 500., 1., "4,900 credits"}, {0., 520., 1., "Fri, 26 Nov 3013"}};
	const Read after(food, Words, {&flight});
	Reader reader;
	reader.Open("");
	Shown(reader, before);
	CHECK( Shown(reader, after).empty() );
}

TEST_CASE( "Coming back to a screen, what is only for who asks is not told as news", "[layer][reader]" ) {
	Read before(Goods("Food", "307", "1"), Words);
	before.values = {{"credits", false, "900 credits"}, {"display: fuel", false, "fuel 100%"}};
	before.values.back().isQuiet = true;
	Read after = before;
	after.values.front().text = "700 credits";
	after.values.back().text = "fuel 50%";
	Reader reader;
	reader.Open("");
	Shown(reader, before);
	reader.Open("");
	CHECK( Shown(reader, after).ends_with("700 credits") );
}

TEST_CASE( "Of what only another article has the period says two with the same name both", "[layer][reader]" ) {
	Picture other;
	other.texts = {{0., 0., 1., "license:"}, {60., 0., 1., "Pilot"}, {0., 20., 1., "license:"}, {60., 20., 1., "Militia"}};
	Read now({}, Words);
	now.Compare("Shuttle", other, Words);
	Reader reader;
	const std::vector<std::string> said = {reader.Value(now, true), reader.Value(now, true), reader.Value(now, true)};
	CHECK( said == std::vector<std::string>{"Shuttle: license: Pilot", "Shuttle: license: Militia", ""} );
}

TEST_CASE( "A value under a screen tells itself what the game explains of it", "[layer][reader]" ) {
	Read now(Goods("Food", "307", "1"), Words);
	now.values = {{"display: fuel", false, "fuel 100%"}, {"display: heat", false, "heat 17%"}};
	for(Read::Value &value : now.values)
		value.isUnder = true;
	now.values.front().explanation = "An ordinary jump consumes 100 fuel.";
	Reader reader;
	reader.Open("");
	Shown(reader, now);
	// Of the row itself the pointer finds it.
	CHECK( reader.Place(now) );
	CHECK( reader.Explanation(now).empty() );
	reader.Value(now, true);
	CHECK( reader.Place(now) == nullptr );
	CHECK( reader.Explanation(now) == "An ordinary jump consumes 100 fuel." );
	reader.Value(now, true);
	CHECK( reader.Explanation(now).empty() );
}

TEST_CASE( "A row that stands nowhere on the screen tells itself what the game explains of it", "[layer][reader]" ) {
	Read now(Goods("Food", "307", "1"), Words);
	now.explanation = "Available job; can accept";
	Reader reader;
	reader.Open("");
	Shown(reader, now);
	CHECK( reader.Explanation(now) == "Available job; can accept" );
	// Not of a value that was said after it.
	reader.Value(now, true);
	CHECK( reader.Explanation(now).empty() );
}

TEST_CASE( "After a key that moves a row with the same name is another one", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	const Picture first = Goods("Mortgage", "307", "1");
	Shown(reader, first);
	reader.Value(Read(first, Words), true);
	reader.Move(true);
	CHECK( Shown(reader, Goods("Mortgage", "471", "1")) == "Mortgage, Price 471" );
	// Even if all of it is the same.
	Picture third = Goods("Mortgage", "471", "1");
	for(Picture::Text &text : third.texts)
		text.y += text.y > 20. ? 20. : 0.;
	third.areas.back().y += 20.;
	reader.Move(true);
	CHECK( Shown(reader, third) == "Mortgage, Price 471" );
	// At the end of the list.
	reader.Move(true);
	CHECK( Shown(reader, third).empty() );
}

TEST_CASE( "When the game chooses nothing any more, that is said", "[layer][reader]" ) {
	Picture picture = Kept("bank", "opened");
	Reader reader;
	reader.Open("Bank");
	Shown(reader, picture);
	reader.Value(Read(picture, Words), true);
	erase_if(picture.areas, [](const Picture::Area &area) { return area.height == 20.; });
	reader.Move(true);
	CHECK( Shown(reader, picture) == "nothing chosen" );
	reader.Move(true);
	CHECK( Shown(reader, picture).empty() );
	CHECK( reader.Place(Read(picture, Words)) == nullptr );
}

TEST_CASE( "What stands beside the list stays only if it is about the row", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	Shown(reader, Goods("Food", "307", "1", "To eat."));
	CHECK( Last(reader, Goods("Food", "307", "1", "To eat.")) == "To eat." );
	CHECK( Shown(reader, Goods("Metal", "471", "4", "To build with.")) == "Metal, To build with." );
	CHECK( Shown(reader, Goods("Plastic", "422", "2", "To build with.")) == "Plastic, Price 422, In Hold 2" );
	CHECK( Shown(reader, Goods("Water", "20", "", "To drink.")) == "Water, To drink." );
	CHECK( Shown(reader, Goods("Metal", "471", "4")) == "Metal" );
}

TEST_CASE( "What the colour of a row means is said also while a value stays", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	Shown(reader, Goods("Food", "307", "1"));
	reader.Value(Read(Goods("Food", "307", "1"), Words), true);
	Picture locked = Goods("Metal", "471", "4");
	locked.areas.back().color = "locked";
	CHECK( Shown(reader, locked) == "Metal, locked, Price 471" );
}

TEST_CASE( "What a key has changed beside the list is not about the next row", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	Shown(reader, Goods("Food", "307", "1", "free: 45"));
	CHECK( Last(reader, Goods("Food", "307", "1", "free: 45")) == "free: 45" );
	CHECK( Shown(reader, Goods("Food", "307", "2", "free: 44")) == "Food, Price 307, In Hold 2" );
	CHECK( Shown(reader, Goods("Metal", "471", "4", "free: 44")) == "Metal, Price 471, In Hold 4" );
}

TEST_CASE( "What was said last has its place, whether a row or a value", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	Shown(reader, Goods("Food", "307", "1", "To eat."));
	const Read food(Goods("Food", "307", "1", "To eat."), Words);
	CHECK( At(reader, food) == Point(0., 30.) );
	reader.Value(food, true);
	CHECK( At(reader, food) == Point(100., 30.) );
	// Of another row that value is said with its name; but if it was the whole row, then that.
	CHECK( Shown(reader, Goods("Metal", "471", "4", "To eat.")) == "Metal, Price 471" );
	CHECK( At(reader, food) == Point(100., 30.) );
	reader.Value(food, true);
	reader.Value(food, true);
	CHECK( At(reader, food) == Point(400., 0.) );
	CHECK( Shown(reader, Goods("Food", "307", "1", "To eat.")) == "Food, Price 307, In Hold 1" );
	CHECK( At(reader, food) == Point(0., 30.) );
	// After semicolon that is the whole again.
	reader.Value(food, false);
	CHECK( At(reader, food) == Point(200., 30.) );
	reader.Where(food);
	CHECK( At(reader, food) == Point(0., 30.) );
	// A value that this one does not have: only the name was said.
	reader.Value(food, true);
	reader.Value(food, false);
	CHECK( Shown(reader, Goods("Water", "20", "", "To eat.")) == "Water" );
	CHECK( At(reader, Read(Goods("Water", "20", "", "To eat."), Words)) == Point(0., 30.) );
}

TEST_CASE( "A button and a value beside the buttons have their place as well", "[layer][reader]" ) {
	Reader menu;
	menu.Open("");
	const Read now(Kept("main menu", "opened"), Words);
	CHECK( menu.Place(now) == nullptr );
	Shown(menu, Kept("main menu", "opened"));
	CHECK( menu.Place(now) == &now.buttons.front().place );
	menu.Value(now, true);
	CHECK( menu.Place(now) == &now.values.front().place );
	menu.Go(now, true);
	CHECK( menu.Place(now) == &now.buttons[1].place );
}

TEST_CASE( "On another page no value stays, and the buttons are said whole", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	Shown(reader, Kept("settings", "opened"));
	CHECK( reader.Value(Read(Kept("settings", "opened"), Words), true) == "100" );
	CHECK( Shown(reader, Kept("volumes", "opened")) == "Audio. Music, 100 percent" );
	CHECK( Shown(reader, Kept("settings 2", "opened")) == "Settings. Flagship Behavior. Control ship with mouse, off" );
	CHECK( reader.Value(Read(Kept("settings 2", "opened"), Words), false).empty() );

	Reader rules;
	rules.Open("Game rules");
	Shown(rules, Kept("game rules", "opened"));
	const Read page(Kept("game rules", "opened"), Words);
	rules.Value(page, true);
	rules.Value(page, true);
	CHECK( Shown(rules, Kept("sets of rules", "opened")) == "Presets. Gamerule Presets: Default, in use" );

	Reader menu;
	menu.Open("");
	Shown(menu, Kept("main menu", "opened"));
	const Read now(Kept("main menu", "opened"), Words);
	CHECK( menu.Value(now, true) == "pilot: Rich Test" );
	CHECK( menu.Go(now, true) == "Manage Pilots..., M" );
	CHECK( Shown(menu, Kept("main menu", "opened")).empty() );
	CHECK( menu.Value(now, true) == "picture: ship/star barge" );
	menu.Value(now, false);
	CHECK( menu.Value(now, false) == "Manage Pilots..., M" );
}

TEST_CASE( "Another chosen button is said", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	Picture picture = Kept("sets of keys", "opened");
	CHECK( Shown(reader, picture) == "Select a saved controls profile: Default: Screen reader (WASD). Load" );
	picture.buttons[0].isChosen = false;
	picture.buttons[2].isChosen = true;
	CHECK( Shown(reader, picture) == "Delete, unavailable" );
	const std::string where = "Select a saved controls profile: Default: Screen reader (WASD). Load. Cancel. "
		"Delete, unavailable, chosen";
	CHECK( reader.Where(Read(picture, Words)) == where );
}

TEST_CASE( "Where the player is, and what is chosen there", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Preferences");
	Shown(reader, Kept("controls", "opened"));
	const std::string where = "Preferences. Controls. Keyboard Navigation. Key. Forward thrust, W";
	CHECK( reader.Where(Read(Kept("controls", "opened"), Words)) == where );
}

TEST_CASE( "Another list of the screen is said by its name, also if the row looks the same", "[layer][reader]" ) {
	Reader reader;
	reader.Open("Manage pilots");
	Picture picture = Kept("load and save", "opened");
	CHECK( Shown(reader, picture) == "Manage pilots. Saved games. Rich Test" );
	const std::string where = "Manage pilots. Saved games. Rich Test. another list: Pilots";
	CHECK( reader.Where(Read(picture, Words)) == where );
	reader.Move(true);
	CHECK( Shown(reader, Kept("load and save", "down")) == "before the loan" );
	reader.Move(true);
	CHECK( Shown(reader, picture) == "Rich Test" );
	for(Picture::List &list : picture.lists)
		list.isChosen = !list.isChosen;
	reader.Move(true);
	CHECK( Shown(reader, picture) == "Pilots. Rich Test" );
	reader.Move(true);
	CHECK( Shown(reader, picture).empty() );
}

TEST_CASE( "Bars and buttons are walked to both ends, and the ends are silent", "[layer][reader]" ) {
	const Read volumes(Kept("volumes", "opened"), Words);
	Reader reader;
	reader.Open("Preferences");
	Shown(reader, Kept("volumes", "opened"));
	CHECK( reader.Go(volumes, false).empty() );
	CHECK( reader.Go(volumes, true) == "UI, 100 percent" );
	// The answer to the key was all there is to say.
	CHECK( Shown(reader, Kept("volumes", "opened")).empty() );
	for(std::size_t i = 0; i < volumes.bars.size(); ++i)
		reader.Go(volumes, true);
	CHECK( reader.At(volumes)->name == "volume" );
	CHECK( reader.Go(volumes, true).empty() );
	CHECK( reader.Go(volumes, false) == "Alerts, 100 percent" );
}

TEST_CASE( "The place is that of a button and not of its number", "[layer][reader]" ) {
	Reader reader;
	reader.Open("");
	const Read before = Buttons({"New Pilot", "Quit"});
	CHECK( reader.At(before) == nullptr );
	CHECK( reader.Go(before, true) == "New Pilot, N" );
	CHECK( reader.At(before)->key == 'n' );
	// With another one before it, it is still the same button; and when it is gone there is none.
	CHECK( reader.At(Buttons({"Enter Ship", "New Pilot"}))->key == 'n' );
	CHECK( reader.At(Buttons({"Enter Ship", "Quit"})) == nullptr );
	CHECK( reader.Go(Buttons({"Enter Ship", "Quit"}), true) == "Enter Ship, E" );
	CHECK( reader.Go(Buttons({}), true).empty() );
}
TEST_CASE( "The values begin where the screen says, if it says so", "[layer][reader]" ) {
	Reader reader;
	Read now(Goods("Food", "307", "1"), Words);
	now.first = "In Hold";
	CHECK( reader.Value(now, true) == "In Hold 1" );
	CHECK( reader.Staying().value_or(Read::Value()).name == "In Hold" );
	CHECK( reader.Value(now, false) == "Price 307" );
	reader.Value(now, false);
	CHECK( !reader.Staying() );
	now.first = "nothing here";
	CHECK( reader.Value(now, true) == "Price 307" );
}

TEST_CASE( "The same row under another title is said, for the list is in another order", "[layer][reader]" ) {
	Reader reader;
	Read now(Goods("Food", "307", "1"), Words);
	now.list = "goods";
	Shown(reader, now);
	Read other = now;
	other.title = "Highest price first";
	CHECK( Answered(reader, now, other) == "Highest price first. " + now.row );
}
// #endregion unit tests



} // test namespace
