/* test_outcome.cpp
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
#include "../../../../source/layer/Outcome.h"

// ... and any system includes needed for the test file.
#include "screens.h"

#include <string>

namespace { // test namespace

// #region mock data
// Two frames after a key all that it does is done.
std::string After(Outcome &outcome, const Outcome::State &state, bool isAnswered = false)
{
	outcome.Press();
	const std::string text = outcome.Step(state, isAnswered, Words);
	return text + outcome.Step(state, isAnswered, Words) + outcome.Step(state, isAnswered, Words);
}
// #endregion mock data



// #region unit tests
TEST_CASE( "A key in flight that changes nothing says so, once", "[layer][outcome]" ) {
	Outcome outcome;
	CHECK( outcome.Step({}, false, Words).empty() );
	CHECK( After(outcome, {}) == "Nothing changes here." );
	CHECK( After(outcome, {}, true).empty() );
}

TEST_CASE( "What a key chooses is told elsewhere", "[layer][outcome]" ) {
	Outcome outcome;
	const int ship = 0;
	const Outcome::State chosen = {{&ship}, "", false, 0};
	CHECK( After(outcome, chosen).empty() );
	CHECK( After(outcome, chosen) == "Nothing changes here." );
}

TEST_CASE( "What the ship goes to do is said if the game does not", "[layer][outcome]" ) {
	Outcome outcome;
	const Outcome::State landing = {{}, "Landing on Luna.", true, 0};
	CHECK( After(outcome, landing) == "Landing on Luna." );
	// Of the same key a second time nothing comes.
	CHECK( After(outcome, landing) == "Nothing changes here." );
	CHECK( After(outcome, {}).empty() );
	// Also if the game said something else, that the ship no longer jumps.
	CHECK( After(outcome, landing, true) == "Landing on Luna." );
	CHECK( After(outcome, {{}, "", true, 0}).empty() );
}

TEST_CASE( "The zoom is said", "[layer][outcome]" ) {
	Outcome outcome;
	CHECK( After(outcome, {{}, "", false, 71}) == "Zoom 71 percent." );
}

TEST_CASE( "Of a key that opened a screen nothing is said when that closes", "[layer][outcome]" ) {
	Outcome outcome;
	outcome.Press();
	outcome.Open();
	CHECK( outcome.Step({}, false, Words).empty() );
	CHECK( outcome.Step({}, false, Words).empty() );
}

TEST_CASE( "For two frames something may still come of a key", "[layer][outcome]" ) {
	Outcome outcome;
	CHECK( !outcome.IsPending() );
	outcome.Press();
	CHECK( outcome.IsPending() );
	outcome.Step({}, false, Words);
	CHECK( outcome.IsPending() );
	outcome.Step({}, false, Words);
	CHECK( !outcome.IsPending() );
}
// #endregion unit tests



} // test namespace
