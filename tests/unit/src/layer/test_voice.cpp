/* test_voice.cpp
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
#include "../../../../source/layer/Voice.h"

// ... and any system includes needed for the test file.
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <random>
#include <regex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace { // test namespace

// #region mock data
using Calls = std::vector<std::wstring>;

// What reached NVDA. Its functions are given nothing that could hold this.
Calls &Reached()
{
	static Calls calls;
	return calls;
}

Calls Taken()
{
	return std::exchange(Reached(), {});
}

unsigned long Cancel()
{
	Reached().emplace_back(L"stop");
	return 0;
}

unsigned long Speak(const wchar_t *text)
{
	Reached().push_back(std::wstring(L"speech: ") + text);
	return 0;
}

unsigned long Braille(const wchar_t *text)
{
	Reached().push_back(std::wstring(L"braille: ") + text);
	return 0;
}

const Voice::Nvda NVDA = {Cancel, Speak, Braille};

// What comes of it when these are said in one frame.
Calls Said(Voice &voice, const std::vector<std::string> &texts)
{
	for(const std::string &text : texts)
		voice.Say(text);
	voice.Step();
	return Taken();
}

// What comes of it when the key for what was said before is pressed, and the one for forward again.
Calls Back(Voice &voice)
{
	voice.Back();
	return Taken();
}

Calls Forward(Voice &voice)
{
	voice.Forward();
	return Taken();
}
// #endregion mock data



// #region unit tests
TEST_CASE( "A text is said once a frame has passed, the same in speech and in braille", "[layer][voice]" ) {
	Voice voice;
	voice.Through(NVDA);
	voice.Say("Shields at half");
	CHECK( Taken().empty() );
	voice.Step();
	CHECK( Taken() == Calls{L"speech: Shields at half", L"braille: Shields at half"} );
	CHECK( Said(voice, {""}).empty() );
}

TEST_CASE( "What comes together is spoken apart, and stands on the braille display together", "[layer][voice]" ) {
	Voice voice;
	voice.Through(NVDA);
	const Calls calls = {L"speech: Paused.", L"speech: Paused.", L"braille: Paused. Paused."};
	CHECK( Said(voice, {"Paused.", "Paused."}) == calls );
}

TEST_CASE( "On the braille display nothing is replaced before it can be read", "[layer][voice]" ) {
	Voice voice;
	voice.Through(NVDA);
	Said(voice, {"You receive 750 credits."});
	CHECK( Said(voice, {"Flying in Rutilicus"}).back() == L"braille: You receive 750 credits. Flying in Rutilicus" );
	std::this_thread::sleep_for(std::chrono::milliseconds(600));
	CHECK( Said(voice, {"Hull critical"}).back() == L"braille: Hull critical" );
	voice.Stop();
	CHECK( Said(voice, {"Hull 9 percent"}).back() == L"braille: Hull 9 percent" );
}

TEST_CASE( "A key stops what is being said, and nothing that comes after it", "[layer][voice]" ) {
	Voice voice;
	voice.Through(NVDA);
	Said(voice, {"A long story"});
	voice.Stop();
	CHECK( Taken() == Calls{L"stop"} );
	CHECK( Said(voice, {"You receive 750 credits."}).front() == L"speech: You receive 750 credits." );
	CHECK( Said(voice, {"Flying in Rutilicus"}).front() == L"speech: Flying in Rutilicus" );
}

TEST_CASE( "Of two keys in one frame the answer to the last is heard, and the other is not lost", "[layer][voice]" ) {
	Voice voice;
	voice.Through(NVDA);
	voice.Stop();
	voice.Say("Food");
	voice.Stop();
	CHECK( Taken().back() == L"stop" );
	CHECK( Said(voice, {"Clothing"}) == Calls{L"speech: Clothing", L"braille: Clothing"} );
	Back(voice);
	CHECK( Back(voice).at(1) == L"speech: Food" );
}

TEST_CASE( "What was said before comes back one by one, and forward again", "[layer][voice]" ) {
	Voice voice;
	voice.Through(NVDA);
	CHECK( Back(voice).empty() );
	CHECK( Forward(voice).empty() );
	Said(voice, {"one", "two"});
	Said(voice, {"three"});
	CHECK( Forward(voice).empty() );
	CHECK( Back(voice) == Calls{L"stop", L"speech: three", L"braille: three"} );
	CHECK( Back(voice).at(1) == L"speech: two" );
	CHECK( Back(voice).at(1) == L"speech: one" );
	CHECK( Back(voice).empty() );
	CHECK( Forward(voice).at(1) == L"speech: two" );
	CHECK( Forward(voice).at(1) == L"speech: three" );
	CHECK( Forward(voice).empty() );
}

TEST_CASE( "Reading back keeps its place until another key is pressed", "[layer][voice]" ) {
	Voice voice;
	voice.Through(NVDA);
	Said(voice, {"one", "two", "three"});
	Back(voice);
	CHECK( Back(voice).at(1) == L"speech: two" );
	Said(voice, {"four"});
	CHECK( Back(voice).at(1) == L"speech: one" );
	voice.Stop();
	Taken();
	CHECK( Back(voice).at(1) == L"speech: four" );
}

TEST_CASE( "Nothing is lost of what two threads say", "[layer][voice]" ) {
	constexpr int MANY = 5000;
	Voice voice;
	voice.Through(NVDA);
	std::thread engine([&voice] {
		for(int i = 0; i < MANY; ++i)
			voice.Say("engine");
	});
	for(int i = 0; i < MANY; ++i)
	{
		voice.Say("key");
		voice.Step();
	}
	engine.join();
	voice.Step();
	const Calls calls = Taken();
	CHECK( std::ranges::count(calls, L"speech: engine") == MANY );
	CHECK( std::ranges::count(calls, L"speech: key") == MANY );
}

TEST_CASE( "Every letter arrives, and a sign for what is none", "[layer][voice]" ) {
	Voice voice;
	voice.Through(NVDA);
	CHECK( Said(voice, {"Gr\xC3\xB6\xC3\x9F" "e \xF0\x9F\x9A\x80"}).front() == L"speech: Gr\u00F6\u00DFe \U0001F680" );
	CHECK( Said(voice, {"Espa\xF1" "a"}).front() == L"speech: Espa\uFFFD" "a" );
	CHECK( Said(voice, {"caf\xE9"}).front() == L"speech: caf\uFFFD" );
}

TEST_CASE( "The log has every key and text, also when nobody hears it", "[layer][voice]" ) {
	const std::filesystem::path folder = std::filesystem::temp_directory_path()
		/ ("endless sky test_voice " + std::to_string(std::random_device()()));
	std::filesystem::create_directory(folder);
	{
		Voice voice;
		voice.Open(folder);
		voice.Through(NVDA);
		voice.Through({});
		voice.Key(SDLK_DOWN, KMOD_NONE, "MenuPanel");
		voice.Key(SDLK_RETURN, KMOD_LCTRL | KMOD_LSHIFT | KMOD_RALT, "MainPanel");
		voice.Stop();
		Said(voice, {"Enter Ship"});
		voice.Back();
		CHECK( Taken().empty() );
	}
	std::vector<std::string> lines;
	{
		std::ifstream log(folder / "accessibility log.txt");
		for(std::string line; std::getline(log, line); )
			lines.push_back(std::regex_replace(line, std::regex(R"(^\d+\.\d\d )"), ""));
	}
	std::filesystem::remove_all(folder);
	const std::vector<std::string> expected = {"[key] Down on MenuPanel", "[key] Control+Shift+Alt+Return on MainPanel",
		"[said] Enter Ship", "[said] Enter Ship"};
	CHECK( lines == expected );
}

TEST_CASE( "The client of NVDA lies among the resources, and may be missing", "[layer][voice]" ) {
	CHECK_FALSE( Voice::Load("no such folder") );
#ifdef _WIN32
	const Voice::Nvda client = Voice::Load(std::filesystem::absolute("..")).value_or(Voice::Nvda());
	CHECK( client.cancelSpeech );
	CHECK( client.speakText );
	CHECK( client.brailleMessage );
#endif
}
// #endregion unit tests



} // test namespace
