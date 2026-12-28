/* test_tour.cpp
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
#include "../../../../source/layer/Tour.h"

// ... and any system includes needed for the test file.
#include "../../../../source/Mission.h"
#include "../../../../source/Planet.h"
#include "../../../../source/System.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace { // test namespace

// #region mock data
using Places = std::vector<Trail::Place>;

// They lie in a row, each a day from the next.
const std::array<System, 9> SYSTEMS{};
const std::array<Planet, 9> PLANETS{};
const std::array<Mission, 9> MISSIONS{};

double Days(const System *from, const System *to)
{
	return std::abs(static_cast<double>(to - from));
}

Trail::Place Fly(std::size_t number)
{
	return {&SYSTEMS.at(number)};
}

Trail::Place Land(std::size_t number)
{
	return {&SYSTEMS.at(number), &PLANETS.at(number)};
}

// The mission with this number, that ends on the planet with this one.
Tour::Errand To(std::size_t mission, std::size_t end, double deadline = std::numeric_limits<double>::max(),
	Places stops = {})
{
	stops.push_back(Land(end));
	return {&MISSIONS.at(mission), stops, false, deadline};
}

// Past which systems it goes, by their number.
std::vector<std::ptrdiff_t> Systems(const Tour &tour)
{
	std::vector<std::ptrdiff_t> numbers(tour.Places().size());
	std::ranges::transform(tour.Places(), numbers.begin(), [](const Trail::Place &place) {
		return place.system - SYSTEMS.data(); });
	return numbers;
}

using Numbers = std::vector<std::ptrdiff_t>;
using Dropped = std::vector<const Mission *>;
using Unknown = std::vector<const System *>;
// #endregion mock data



// #region unit tests
TEST_CASE( "Without a deadline the tour takes the fewest days", "[layer][tour]" ) {
	const Tour tour({To(0, 8), To(1, 3), To(2, 5), To(3, 8)}, Fly(4), Days);
	CHECK( Systems(tour) == Numbers{3, 5, 8} );
	CHECK( tour.Dropped().empty() );
	CHECK( Tour({}, Fly(4), Days).Places().empty() );
	// Where the player is there is nothing to go to.
	CHECK( Systems(Tour({To(0, 4), To(1, 5)}, Land(4), Days)) == Numbers{5} );
}

TEST_CASE( "A mission ends after its stops, whichever is nearer", "[layer][tour]" ) {
	const Tour tour({To(0, 5, std::numeric_limits<double>::max(), {Land(8), Fly(3)}), To(1, 6)}, Fly(4), Days);
	CHECK( Systems(tour) == Numbers{3, 6, 8, 5} );
	// It comes back to where the player is.
	CHECK( Systems(Tour({To(0, 4, 9., {Fly(5)})}, Fly(4), Days)) == Numbers{5, 4} );
}

TEST_CASE( "The tour goes to the nearest first only if no other mission comes too late by that", "[layer][tour]" ) {
	// To the one on the left and back again takes 2 days, and a third one to take off there.
	const auto Route = [](double deadline) {
		return Systems(Tour({To(0, 3), To(1, 6, deadline)}, Fly(4), Days)); };
	CHECK( Route(5.) == Numbers{3, 6} );
	CHECK( Route(4.) == Numbers{6, 3} );
	// What only has to be flown past takes no day more.
	const Tour::Errand past = {&MISSIONS.at(0), {Fly(3)}};
	CHECK( Systems(Tour({past, To(1, 6, 4.)}, Fly(4), Days)) == Numbers{3, 6} );
	// Neither does a mission that ends on the same planet.
	CHECK( Systems(Tour({To(0, 6), past, To(1, 6, 4.)}, Fly(4), Days)) == Numbers{3, 6} );
	// Off a planet takes a day.
	CHECK( Systems(Tour({past, To(1, 6, 4.)}, Land(4), Days)) == Numbers{6, 3} );
}

TEST_CASE( "The most urgent mission does not come first if there is time for one on the way", "[layer][tour]" ) {
	CHECK( Systems(Tour({To(0, 8, 5.), To(1, 6), To(2, 3, 20.)}, Fly(4), Days)) == Numbers{6, 8, 3} );
	CHECK( Systems(Tour({To(0, 8, 4.), To(1, 6), To(2, 3, 20.)}, Fly(4), Days)) == Numbers{8, 6, 3} );
	// Neither the nearest first nor the most urgent.
	CHECK( Systems(Tour({To(0, 2, 3.), To(1, 5, 8.), To(2, 3, 9.)}, Land(4), Days)) == Numbers{2, 3, 5} );
}

TEST_CASE( "What there is no time for is left out and told", "[layer][tour]" ) {
	const Tour tour({To(0, 8, 3.), To(1, 5)}, Fly(4), Days);
	CHECK( Systems(tour) == Numbers{5} );
	CHECK( tour.Dropped() == Dropped{&MISSIONS.at(0)} );
	// The stops of a mission count.
	CHECK( Tour({To(0, 5, 3., {Land(6)})}, Fly(4), Days).Dropped() == Dropped{&MISSIONS.at(0)} );
	CHECK( Tour({To(0, 5, 4., {Land(6)})}, Fly(4), Days).Dropped().empty() );
}

TEST_CASE( "Of two missions in opposite directions the one stays that is not offered again", "[layer][tour]" ) {
	std::vector<Tour::Errand> errands = {To(0, 2, 2.), To(1, 6, 3.)};
	CHECK( Systems(Tour(errands, Fly(4), Days)) == Numbers{2} );
	errands.back().isUnique = true;
	const Tour tour(errands, Fly(4), Days);
	CHECK( Systems(tour) == Numbers{6} );
	CHECK( tour.Dropped() == Dropped{&MISSIONS.at(0)} );
}

TEST_CASE( "What finds no place at first gets one before the others if that helps", "[layer][tour]" ) {
	const Tour tour({To(0, 3, 5.), To(1, 5, 7.), To(2, 8, 9.)}, Fly(4), Days);
	CHECK( Systems(tour) == Numbers{3, 5, 8} );
	CHECK( tour.Dropped().empty() );
}

TEST_CASE( "On more planets of one system the player lands one after the other", "[layer][tour]" ) {
	const Trail::Place second = {&SYSTEMS.at(5), &PLANETS.at(6)};
	const Tour tour({To(0, 5), {&MISSIONS.at(1), {second}, false, 1.}}, Fly(4), Days);
	CHECK( tour.Places() == Places{second, Land(5)} );
	CHECK( tour.Dropped().empty() );
}

TEST_CASE( "To where no way is known the tour does not go, and it tells that", "[layer][tour]" ) {
	const auto NotTo = [](const System *from, const System *to) {
		return to == &SYSTEMS.at(8) ? std::numeric_limits<double>::infinity() : Days(from, to); };
	// Of such a mission the rest is still done.
	const Tour tour({To(0, 8, 9., {Fly(3)}), To(1, 5, 9., {Fly(8)})}, Fly(4), NotTo);
	CHECK( Systems(tour) == Numbers{3, 5} );
	CHECK( tour.Unknown() == Unknown{&SYSTEMS.at(8)} );
	CHECK( tour.Dropped().empty() );
}

TEST_CASE( "To where no way back is known the tour goes last, and of two of these to one", "[layer][tour]" ) {
	const auto OneWay = [](const System *from, const System *to) {
		return from == &SYSTEMS.at(5) || from == &SYSTEMS.at(8) ? std::numeric_limits<double>::infinity()
			: Days(from, to); };
	CHECK( Systems(Tour({To(0, 5), To(1, 7)}, Fly(4), OneWay)) == Numbers{7, 5} );
	const Tour either({To(0, 5), To(1, 8)}, Fly(4), OneWay);
	CHECK( Systems(either) == Numbers{5} );
	CHECK( either.Unknown() == Unknown{&SYSTEMS.at(8)} );
	CHECK( either.Dropped().empty() );
}
// #endregion unit tests



} // test namespace
