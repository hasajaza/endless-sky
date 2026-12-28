/* test_keys.cpp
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
#include "../../../../source/layer/Keys.h"

// ... and any system includes needed for the test file.
#include "controls.h"

#include <algorithm>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
// Every command of a controls profile, with the numbers of its keys. A second one is for a profile that has
// the first itself.
std::map<std::string, std::string> Profile(const std::string &name)
{
	std::map<std::string, std::string> profile;
	std::ifstream file("../controls/" + name + ".txt");
	for(std::string line; std::getline(file, line); )
		if(const std::size_t end = line.find(' ', line.rfind('"') + 1); end != std::string::npos)
			profile[line.substr(0, end)] = line.substr(end + 1);
	return profile;
}

// A profile of the game, with what it leaves out.
void LoadWithOurs(const std::string &name)
{
	LoadControls(name);
	Command::FillGaps("../controls/" + SCREEN_READER + ".txt");
}

// To go through what is around the ship, and to go there.
const std::string LOOK = "Next thing around you\nPrevious thing around you\nNext kind of things\n"
	"Previous kind of things\nGo there\n";

// What these keys do for our layer in flight, each on a line.
std::string InFlight(const std::vector<SDL_Keycode> &keys)
{
	std::string names;
	for(const SDL_Keycode key : keys)
		names += Keys::Ours(key, KMOD_NONE, true).Description() + '\n';
	return names;
}
// #endregion mock data



// #region unit tests
TEST_CASE( "Our controls are those of the game with ours and one to scan, and fast forward moved", "[layer][keys]" ) {
	const std::map<std::string, std::string> game = Profile("Modern (WASD)");
	const std::map<std::string, std::string> ours = Profile(SCREEN_READER);
	std::set<std::string> other;
	for(const auto &[name, key] : ours)
		if(!game.contains(name) || game.at(name) != key)
			other.insert(name);
	const std::set<std::string> expected = {
		"\"Explain what was said\"", "\"Fleet: Scan my target\"", "\"Go there\"", "\"Next kind of things\"",
		"\"Next thing around you\"", "\"Previous kind of things\"",
		"\"Previous thing around you\"", "\"Repeat what came after\"", "\"Repeat what was said\"", "\"Say the next value\"",
		"\"Say the previous value\"", "\"Say where you are\"", "\"Toggle fast-forward\""};
	CHECK( other == expected );
	CHECK( ours.size() == game.size() + 11 );
}

TEST_CASE( "A ship is scanned with a letter that nothing else has", "[layer][keys]" ) {
	LoadControls(SCREEN_READER);
	CHECK( Command::SCAN_ORDER.KeyName() == "O" );
	CHECK( !Command::SCAN_ORDER.HasConflict() );
}

TEST_CASE( "Caps Lock is left to NVDA", "[layer][keys]" ) {
	LoadControls(SCREEN_READER);
	CHECK( !Command(SDLK_CAPSLOCK) );
	CHECK( Command::FASTFORWARD.KeyName() == "F12" );
	CHECK( !Command::FASTFORWARD.HasConflict() );
}

TEST_CASE( "The signs beside the letters are ours", "[layer][keys]" ) {
	LoadControls(SCREEN_READER);
	CHECK( Keys::Ours('[', KMOD_NONE, false).Description() == "Repeat what was said" );
	CHECK( Keys::Ours(']', KMOD_NONE, false).Description() == "Repeat what came after" );
	CHECK( Keys::Ours(';', KMOD_NONE, false).Description() == "Say where you are" );
	CHECK( Keys::Ours(',', KMOD_NONE, false).Description() == "Say the previous value" );
	CHECK( Keys::Ours('.', KMOD_NONE, false).Description() == "Say the next value" );
	CHECK( Keys::Ours('\'', KMOD_NONE, false).Description() == "Explain what was said" );
}

TEST_CASE( "The arrows are ours in flight only, and not with Control or Alt", "[layer][keys]" ) {
	LoadControls(SCREEN_READER);
	CHECK( Keys::Ours(SDLK_DOWN, KMOD_NONE, true).Description() == "Next thing around you" );
	CHECK( Keys::Ours(SDLK_UP, KMOD_LSHIFT, true).Description() == "Previous thing around you" );
	CHECK( Keys::Ours(SDLK_RIGHT, KMOD_NONE, true).Description() == "Next kind of things" );
	CHECK( Keys::Ours(SDLK_LEFT, KMOD_NONE, true).Description() == "Previous kind of things" );
	CHECK( Keys::IsLook(Keys::Ours(SDLK_LEFT, KMOD_NONE, true)) );
	CHECK( Keys::Ours(SDLK_RETURN, KMOD_NONE, true).Description() == "Go there" );
	// The full screen.
	CHECK( !Keys::Ours(SDLK_RETURN, KMOD_LALT, true) );
	CHECK( Keys::Ours(SDLK_RETURN, KMOD_LSHIFT, true).Description() == "Go there" );
	CHECK( !Keys::Ours(SDLK_DOWN, KMOD_NONE, false) );
	CHECK( !Keys::Ours(SDLK_DOWN, KMOD_LCTRL, true) );
	CHECK( !Keys::IsLook(Keys::Ours(',', KMOD_NONE, true)) );
	// With Shift this one is for a weapon by its name.
	CHECK( Keys::Ours('q', KMOD_LSHIFT, true).Description() == "Select secondary weapon" );
	CHECK( !Keys::Ours('q', KMOD_NONE, true) );
	CHECK( !Keys::Ours('q', KMOD_LSHIFT, false) );
}

TEST_CASE( "Every command of ours has a key of its own, and an explanation", "[layer][keys]" ) {
	LoadControls(SCREEN_READER);
	CHECK( Keys::AreAllSet() );
	std::ostringstream texts;
	texts << std::ifstream("../data/_ui/layer.txt").rdbuf();
	std::vector<Command> commands;
	for(const SDL_Keycode key : {SDLK_LEFTBRACKET, SDLK_RIGHTBRACKET, SDLK_SEMICOLON, SDLK_COMMA, SDLK_PERIOD, SDLK_QUOTE})
		commands.push_back(Keys::Ours(key, KMOD_NONE, false));
	for(const SDL_Keycode key : {SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT, SDLK_RETURN})
		commands.push_back(Keys::Ours(key, KMOD_NONE, true));
	for(const Command &command : commands)
	{
		CHECK( !command.HasConflict() );
		CHECK( texts.str().find("tip \"" + command.Description() + "\"") != std::string::npos );
	}
}

TEST_CASE( "The game keeps its keys, and all of them in a profile without ours", "[layer][keys]" ) {
	LoadControls(SCREEN_READER);
	CHECK( !Keys::Ours('w', KMOD_NONE, false) );
	LoadControls("Modern (WASD)");
	CHECK( !Keys::Ours('[', KMOD_NONE, false) );
	CHECK( !Keys::AreAllSet() );
}

TEST_CASE( "A profile without ours gets our keys, and keeps what it has itself", "[layer][keys]" ) {
	LoadWithOurs("Modern (WASD)");
	CHECK( Keys::AreAllSet() );
	CHECK( InFlight({SDLK_DOWN, SDLK_UP, SDLK_RIGHT, SDLK_LEFT, SDLK_RETURN}) == LOOK );
	CHECK( InFlight({SDLK_PERIOD}) == "Say the next value\n" );
	CHECK( Command::FASTFORWARD.KeyName() == "CapsLock" );
	// It has this one without a key.
	CHECK( !Command::SCAN_ORDER.HasBinding() );
}

TEST_CASE( "Where the arrows steer our keys for them are others", "[layer][keys]" ) {
	LoadWithOurs("Classic (Arrow Keys)");
	CHECK( Keys::AreAllSet() );
	CHECK( Command(SDLK_DOWN).Description() == "Reverse" );
	const std::vector<SDL_Keycode> keys = {SDLK_END, SDLK_HOME, SDLK_PAGEDOWN, SDLK_PAGEUP, SDLK_RETURN, SDLK_DOWN};
	CHECK( InFlight(keys) == LOOK + "\n" );
	CHECK( Command::SCAN_ORDER.KeyName() == "O" );
	CHECK( std::ranges::none_of(keys, [](SDL_Keycode key) { return Command(key).HasConflict(); }) );
}

TEST_CASE( "A key that is held with another, or changes the volume, does nothing by itself", "[layer][keys]" ) {
	const auto aside = {SDLK_LSHIFT, SDLK_RCTRL, SDLK_LALT, SDLK_LGUI, SDLK_MUTE, SDLK_VOLUMEUP, SDLK_VOLUMEDOWN};
	CHECK( std::ranges::all_of(aside, &Keys::IsAside) );
	const auto others = {SDLK_RETURN, SDLK_UP, SDLK_F12, SDLK_a, SDLK_LEFTBRACKET};
	CHECK( std::ranges::none_of(others, &Keys::IsAside) );
}

TEST_CASE( "A key that only moves is told from one that does something", "[layer][keys]" ) {
	const auto movement = {SDLK_UP, SDLK_LEFT, SDLK_HOME, SDLK_END, SDLK_PAGEUP, SDLK_PAGEDOWN};
	CHECK( std::ranges::all_of(movement, &Keys::IsMovement) );
	const auto others = {SDLK_RETURN, SDLK_SPACE, SDLK_DELETE, SDLK_a};
	CHECK( std::ranges::none_of(others, &Keys::IsMovement) );
}

TEST_CASE( "A key for the whole game is told from one for the screen", "[layer][keys]" ) {
	LoadControls(SCREEN_READER);
	CHECK( Keys::IsOfGame(SDLK_F12, KMOD_NONE) );
	CHECK_FALSE( Keys::IsOfGame(SDLK_SPACE, KMOD_NONE) );
	CHECK_FALSE( Keys::IsOfGame(SDLK_RETURN, KMOD_NONE) );
	// The full screen.
	CHECK( Keys::IsOfGame(SDLK_RETURN, KMOD_LALT) );
}

TEST_CASE( "A key that steers is told from one that fires or scans", "[layer][keys]" ) {
	LoadControls(SCREEN_READER);
	const auto steering = {SDLK_w, SDLK_a, SDLK_s, SDLK_d};
	CHECK( std::ranges::all_of(steering, &Keys::IsSteering) );
	for(const Command &command : {Command::PRIMARY, Command::SECONDARY, Command::SCAN})
		CHECK_FALSE( Keys::IsSteering(SDL_GetKeyFromName(command.KeyName().c_str())) );
}

TEST_CASE( "With Control or Alt an arrow or Enter is another key", "[layer][keys]" ) {
	CHECK( Keys::WayOf(SDLK_DOWN, KMOD_NONE) == Keys::Way::DOWN );
	CHECK( Keys::WayOf(SDLK_RETURN, KMOD_LSHIFT) == Keys::Way::ENTER );
	for(const Uint16 mod : {KMOD_LCTRL, KMOD_RCTRL, KMOD_LALT, KMOD_LGUI})
		CHECK( Keys::WayOf(SDLK_RETURN, mod) == Keys::Way::NONE );
	CHECK( Keys::IsMovement(SDLK_DOWN) );
}

TEST_CASE( "On the map some keys go further than an arrow, and not with Control or Alt", "[layer][keys]" ) {
	LoadControls(SCREEN_READER);
	CHECK( Keys::LeapOf(SDLK_HOME, KMOD_NONE) == Keys::Leap::HOME );
	CHECK( Keys::LeapOf(SDLK_SPACE, KMOD_NONE) == Keys::Leap::HOME );
	CHECK( Keys::LeapOf(SDLK_PAGEDOWN, KMOD_NONE) == Keys::Leap::NEXT );
	CHECK( Keys::LeapOf(SDLK_PAGEUP, KMOD_NONE) == Keys::Leap::PREVIOUS );
	CHECK( Keys::LeapOf(SDLK_PAGEUP, KMOD_LCTRL) == Keys::Leap::NONE );
	CHECK( Keys::LeapOf(SDLK_DOWN, KMOD_NONE) == Keys::Leap::NONE );
	// Those with which the game chooses another exit.
	CHECK( Keys::IsLink(SDLK_TAB) );
	CHECK( Keys::IsLink(SDL_GetKeyFromName(Command::JUMP.KeyName().c_str())) );
	CHECK_FALSE( Keys::IsLink(SDLK_DELETE) );
}

TEST_CASE( "With Shift a letter is a capital, as a button of the game has it", "[layer][keys]" ) {
	CHECK( Keys::Typed('r', KMOD_LSHIFT) == 'R' );
	CHECK( Keys::Typed('r', KMOD_CTRL) == 'r' );
	CHECK( Keys::Typed('r', KMOD_NONE) == 'r' );
	for(const SDL_Keycode key : {SDLK_DOWN, SDLK_RETURN, SDLK_LSHIFT})
		CHECK( Keys::Typed(key, KMOD_LSHIFT) == key );
}
// #endregion unit tests



} // test namespace
