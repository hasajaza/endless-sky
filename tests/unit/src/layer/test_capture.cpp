/* test_capture.cpp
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
#include "../../../../source/layer/Capture.h"

// ... and any system includes needed for the test file.
#include "../../../../source/Color.h"
#include "../../../../source/Point.h"
#include "../../../../source/Rectangle.h"
#include "../../../../source/Screen.h"

#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
// Panels and buffers are only told apart, never looked into.
const int ONE = 1;
const int TWO = 2;
const auto *const PANEL = reinterpret_cast<const Panel *>(&ONE);
const auto *const OTHER = reinterpret_cast<const Panel *>(&TWO);
const auto *const BUFFER = reinterpret_cast<const RenderBuffer *>(&ONE);

// The game draws a text without keeping anything of it.
void Write(Capture &capture, const std::string &text, const Point &corner = Point())
{
	const auto whole = capture.Text(text, corner, Color(.5f, .25f, 0.f));
}

void Frame(Capture &capture)
{
	capture.Begin();
	capture.On(PANEL);
}

void Fill(Capture &capture, const std::string &text)
{
	const Rectangle place(Point(-40., 10.), Point(2., 2.));
	capture.Into(BUFFER);
	Write(capture, text, place.Center());
	capture.Area(place, Color(1.f));
	capture.Button("Go", 'g', true, place);
	capture.List("pilots", place, true);
	capture.Sprite("ui/box", place);
	capture.Bar("fuel", 1., place);
	capture.Into(nullptr);
}
// #endregion mock data



// #region unit tests
TEST_CASE( "Each panel has a picture of its own", "[layer][capture]" ) {
	Capture capture;
	CHECK( capture.Of(PANEL) == nullptr );
	Write(capture, "before any panel");
	capture.Begin();
	capture.On(PANEL);
	Write(capture, "Food", Point(100., 50.));
	Write(capture, "");
	capture.Bar("fuel", .25, Rectangle(Point(10., 20.), Point(6., 4.)));
	capture.On(OTHER);
	Write(capture, "Title");
	Write(capture, "Title");
	capture.On(nullptr);
	Write(capture, "after the last panel");

	const Picture *picture = capture.Of(PANEL);
	REQUIRE( picture );
	REQUIRE( picture->texts.size() == 1 );
	CHECK( picture->texts[0].text == "Food" );
	CHECK( picture->texts[0].x == 100. );
	CHECK( picture->texts[0].y == 50. );
	CHECK( picture->texts[0].brightness == .5 );
	REQUIRE( picture->bars.size() == 1 );
	CHECK( picture->bars[0].name == "fuel" );
	CHECK( picture->bars[0].value == .25 );
	CHECK( picture->bars[0].x == 7. );
	CHECK( picture->bars[0].height == 4. );
	CHECK( capture.Of(OTHER)->texts.size() == 2 );

	capture.Begin();
	capture.On(OTHER);
	CHECK( capture.Of(PANEL) == nullptr );
	CHECK( capture.Of(OTHER)->texts.empty() );
}

TEST_CASE( "A text has the name of its colour", "[layer][capture]" ) {
	Capture capture;
	Frame(capture);
	Color color(.5f, .5f, .1f);
	color.SetTrueName("flagship");
	{
		const auto whole = capture.Text("Calico Doubt", Point(), color);
	}
	CHECK( capture.Of(PANEL)->texts.front().color == "flagship" );
}

TEST_CASE( "What is empty is kept where the interface has a place for it", "[layer][capture]" ) {
	Capture capture;
	Frame(capture);
	Write(capture, "");
	CHECK( capture.Of(PANEL)->texts.empty() );
	{
		const auto whole = capture.Text("", Point(315., 7.), Color(.5f), true);
	}
	REQUIRE( capture.Of(PANEL)->texts.size() == 1 );
	CHECK( capture.Of(PANEL)->texts[0].x == 315. );
}

TEST_CASE( "What lies under a panel is in sight until something is laid over it", "[layer][capture]" ) {
	Capture capture;
	Frame(capture);
	Write(capture, "Sol");
	capture.On(OTHER);
	REQUIRE( capture.Under(OTHER).size() == 1 );
	CHECK( capture.Under(OTHER).front() == capture.Of(PANEL) );
	CHECK( capture.Under(PANEL).empty() );
	SECTION( "The stars" ) {
		capture.Cover();
	}
	SECTION( "What a dialog darkens it with, which is no area of its own" ) {
		Screen::SetRaw(1000, 800, true);
		capture.Area(Rectangle(Point(), Screen::Dimensions()), Color(0.f, .5f));
		CHECK( capture.Of(OTHER)->areas.empty() );
		Screen::SetRaw(0, 0, true);
	}
	CHECK( capture.Under(OTHER).empty() );
	capture.Begin();
	CHECK( capture.Under(OTHER).empty() );
}

TEST_CASE( "Each time that the game tells of a list a part of the screen begins", "[layer][capture]" ) {
	Capture capture;
	Frame(capture);
	Write(capture, "_Done");
	capture.About("ship");
	Write(capture, "model:");
	capture.About("ship");
	Write(capture, "Hyperdrive");
	const std::vector<Picture::Text> &texts = capture.Of(PANEL)->texts;
	CHECK( texts[0].section == 0 );
	CHECK( texts[1].section == 1 );
	CHECK( texts[2].section == 2 );
	// What it told last on this screen is not so of the next one, nor of the same one in the next frame.
	Frame(capture);
	Write(capture, "_Done");
	CHECK( capture.Of(PANEL)->texts.front().section == 0 );
	CHECK_FALSE( capture.Of(PANEL)->texts.front().list );
}

TEST_CASE( "A text knows the list that it is about, if the game tells", "[layer][capture]" ) {
	Capture capture;
	capture.On(PANEL);
	Write(capture, "before");
	capture.About("ships");
	Write(capture, "Star Barge");
	capture.About({});
	Write(capture, "after");
	const std::vector<Picture::Text> &texts = capture.Of(PANEL)->texts;
	REQUIRE( texts.size() == 3 );
	CHECK_FALSE( texts[0].list );
	CHECK( texts[1].list == "ships" );
	CHECK_FALSE( texts[2].list );
}

TEST_CASE( "The side of a screen, from top to bottom, is no area", "[layer][capture]" ) {
	Screen::SetRaw(1000, 800, true);
	Capture capture;
	Frame(capture);
	capture.Area(Rectangle(Point(-400., 0.), Point(200., 800.)), Color(.1f));
	capture.Area(Rectangle(Point(-400., 0.), Point(200., 20.)), Color(.1f));
	Screen::SetRaw(0, 0, true);
	REQUIRE( capture.Of(PANEL)->areas.size() == 1 );
	CHECK( capture.Of(PANEL)->areas[0].height == 20. );
}

TEST_CASE( "What is drawn in pieces is caught once, as a whole", "[layer][capture]" ) {
	Capture capture;
	capture.On(PANEL);
	{
		const auto paragraph = capture.Text("The whole paragraph", Point(), Color(1.f));
		Write(capture, "The");
		{
			const auto word = capture.Text("paragraph", Point(), Color(1.f));
			Write(capture, "para...");
		}
		Write(capture, "whole");
	}
	Write(capture, "Next");
	REQUIRE( capture.Of(PANEL)->texts.size() == 2 );
	CHECK( capture.Of(PANEL)->texts[0].text == "The whole paragraph" );
	CHECK( capture.Of(PANEL)->texts[1].text == "Next" );
}

TEST_CASE( "A text stands where the font draws it, without its shadow", "[layer][capture]" ) {
	Capture capture;
	capture.On(PANEL);
	{
		const auto shadow = capture.Text("No route", Point(1., 59.), Color(0.f));
	}
	Write(capture, "No route", Point(.4, -57.5));
	REQUIRE( capture.Of(PANEL)->texts.size() == 1 );
	CHECK( capture.Of(PANEL)->texts[0].x == 0. );
	CHECK( capture.Of(PANEL)->texts[0].y == -58. );
}

TEST_CASE( "Areas, buttons and sprites are caught by their top left corner", "[layer][capture]" ) {
	const Rectangle place(Point(10., 20.), Point(6., 4.));
	Capture capture;
	capture.On(PANEL);
	Color color(1.f);
	color.SetTrueName("warning");
	capture.Area(place, color);
	capture.Button("Buy", 'b', false, place);
	capture.Button("Cancel", '\0', true, place, true);
	capture.Button("", 'l', true, place);
	capture.Sprite("ui/ship selected", place);
	capture.List("pilots", place, false);
	capture.List("snapshots", place, true);

	const Picture &picture = *capture.Of(PANEL);
	REQUIRE( picture.areas.size() == 1 );
	CHECK( picture.areas[0].x == 7. );
	CHECK( picture.areas[0].y == 18. );
	CHECK( picture.areas[0].width == 6. );
	CHECK( picture.areas[0].height == 4. );
	CHECK( picture.areas[0].color == "warning" );
	REQUIRE( picture.buttons.size() == 3 );
	CHECK( picture.buttons[0].label == "Buy" );
	CHECK( picture.buttons[0].key == 'b' );
	CHECK_FALSE( picture.buttons[0].isActive );
	CHECK_FALSE( picture.buttons[0].isChosen );
	CHECK( picture.buttons[1].isChosen );
	CHECK( picture.buttons[0].x == 7. );
	REQUIRE( picture.lists.size() == 2 );
	CHECK( picture.lists[0].name == "pilots" );
	CHECK( picture.lists[0].x == 7. );
	CHECK_FALSE( picture.lists[0].isChosen );
	CHECK( picture.lists[1].isChosen );
	REQUIRE( picture.sprites.size() == 1 );
	CHECK( picture.sprites[0].name == "ui/ship selected" );
	CHECK( picture.sprites[0].y == 18. );
}

TEST_CASE( "An explanation is no part of what stands on the screen", "[layer][capture]" ) {
	Capture capture;
	Frame(capture);
	{
		const auto whole = capture.Explanation("What a hull is.");
		capture.Area(Rectangle(Point(), Point(9., 9.)), Color(1.f));
		Write(capture, "What a hull is.");
	}
	Write(capture, "hull:");
	CHECK( capture.Of(PANEL)->explanation == "What a hull is." );
	CHECK( capture.Of(PANEL)->areas.empty() );
	REQUIRE( capture.Of(PANEL)->texts.size() == 1 );
	CHECK( capture.Of(PANEL)->texts[0].text == "hull:" );
	Frame(capture);
	CHECK( capture.Of(PANEL)->explanation.empty() );
}

TEST_CASE( "What is in a buffer stands on the panel where the buffer is drawn", "[layer][capture]" ) {
	Capture capture;
	Frame(capture);
	Fill(capture, "Row");
	capture.Buffer(BUFFER, Rectangle(Point(100., 200.), Point(100., 100.)));

	const Picture &picture = *capture.Of(PANEL);
	REQUIRE( picture.texts.size() == 1 );
	CHECK( picture.texts[0].text == "Row" );
	CHECK( picture.texts[0].x == 60. );
	CHECK( picture.texts[0].y == 210. );
	REQUIRE( picture.areas.size() == 1 );
	CHECK( picture.areas[0].x == 59. );
	REQUIRE( picture.buttons.size() == 1 );
	CHECK( picture.buttons[0].y == 209. );
	REQUIRE( picture.lists.size() == 1 );
	CHECK( picture.lists[0].x == 59. );
	REQUIRE( picture.sprites.size() == 1 );
	CHECK( picture.sprites[0].x == 59. );
	REQUIRE( picture.bars.size() == 1 );
	CHECK( picture.bars[0].y == 209. );
}

TEST_CASE( "What a list has scrolled past is there, but not in sight", "[layer][capture]" ) {
	Capture capture;
	Frame(capture);
	Fill(capture, "Row");
	// The row is ten points under the middle of the buffer, and only what is at most five from this point is shown.
	capture.Buffer(BUFFER, Rectangle(Point(100., 200.), Point(100., 10.)), Point(0., 8.));
	capture.Buffer(BUFFER, Rectangle(Point(100., 200.), Point(100., 10.)));
	const Picture &picture = *capture.Of(PANEL);
	REQUIRE( picture.texts.size() == 2 );
	CHECK( picture.texts[0].y == 202. );
	CHECK( picture.texts[0].isInSight );
	CHECK( picture.texts[1].y == 210. );
	CHECK_FALSE( picture.texts[1].isInSight );
}

TEST_CASE( "A buffer is on the panel for as long as it is drawn", "[layer][capture]" ) {
	Capture capture;
	Frame(capture);
	Fill(capture, "Row");
	CHECK( capture.Of(PANEL)->texts.empty() );

	// The game fills it once and then only draws it.
	Frame(capture);
	capture.Buffer(BUFFER, Rectangle(Point(), Point(100., 100.)));
	CHECK( capture.Of(PANEL)->texts.size() == 1 );

	// Filled again: in place of what was in it.
	Frame(capture);
	Fill(capture, "Another row");
	capture.Buffer(BUFFER, Rectangle(Point(), Point(100., 100.)));
	REQUIRE( capture.Of(PANEL)->texts.size() == 1 );
	CHECK( capture.Of(PANEL)->texts[0].text == "Another row" );

	Frame(capture);
	capture.Forget(BUFFER);
	capture.Buffer(BUFFER, Rectangle(Point(), Point(100., 100.)));
	CHECK( capture.Of(PANEL)->texts.empty() );
}
// #endregion unit tests

} // test namespace
