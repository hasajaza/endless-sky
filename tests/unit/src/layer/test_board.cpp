/* test_board.cpp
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
#include "../../../../source/layer/Board.h"

// ... and any system includes needed for the test file.
#include "../../../../source/layer/Layer.h"
#include "../../../../source/Mission.h"
#include "../../../../source/MissionPanel.h"
#include "../../../../source/layer/Picture.h"
#include "pilot.h"
#include "../../../../source/layer/Read.h"
#include "saved.h"
#include "screens.h"
#include "../../../../source/layer/Wording.h"

#include <string>
#include <vector>

namespace { // test namespace

// #region mock data
using Texts = std::vector<std::string>;

// A job on offer with this name, the last sign of its number, what it pays and where it leads.
std::string Paid(const std::string &name, char number, int payment, const std::string &destination,
	const std::string &more = {})
{
	return "\"available job\" " + name + "\n\tname " + name + "\n\tuuid 8fdba276-5761-4c5c-b2fb-27881ebb9b0" + number
		+ "\n\tjob\n\tdestination " + destination + "\n" + more + "\ton complete\n\t\tpayment "
		+ std::to_string(payment) + "\n";
}

const std::string THREE = Paid("Alpha", '1', 100, "Home")
	+ Paid("Beta", '2', 900, "Stall", "\tdescription `Carry it.`\n")
	+ Paid("Gamma", '3', 500, "Home", "\tstopover Kiosk\n");

// The job board of the game, opened in a saved game.
struct Jobs {
	explicit Jobs(PlayerInfo &player)
		: panel(player), board(Layer::Get().board) {}

	std::string Title() const { return board.Tell({}, Words).title; }

	std::string Pressed(SDL_Keycode key, Uint16 mod = KMOD_NONE)
	{
		const std::string text = board.Press(key, mod, "No way.", Words).value_or("for the game");
		return Wording::Sentences({text, board.Tell({}, Words).row});
	}

	// The names of the jobs in the order in which they stand.
	Texts Names()
	{
		Texts names;
		std::string row = Pressed(SDLK_HOME);
		for(std::string before; row != before; row = Pressed(SDLK_DOWN))
		{
			names.push_back(row.substr(0, row.find(',')));
			before = row;
		}
		return names;
	}


	MissionPanel panel;
	Board &board;
};
// #endregion mock data



// #region unit tests
TEST_CASE( "The room beside the lists is told whatever goes by behind it on the map", "[layer][board]" ) {
	Picture picture = Kept("job board", "opened");
	// The name of a region is a picture on the map, and that moves.
	picture.sprites.push_back({{-1000., -1000., 2000., 2000.}, "label/rim"});
	std::vector<std::string> told;
	for(const Read::Value &value : Board::Room(picture, Words))
		told.push_back(value.name + " / " + value.text);
	const std::vector<std::string> expected = {"cargo space free / cargo space free: 45 tons",
		"passenger space / passenger space: 6 bunks", "today's date / today's date: Thu, 25 Nov 3013"};
	CHECK( told == expected );
}

TEST_CASE( "The jobs stand in another order by the value that was heard last, or by the payment", "[layer][board]" ) {
	World();
	Loaded saved(THREE);
	Jobs jobs(saved.player);
	CHECK( jobs.Names() == Texts{"Alpha", "Beta", "Gamma"} );
	jobs.board.Reorder("");
	CHECK( jobs.Title() == "Jobs, highest payment first" );
	CHECK( jobs.Names() == Texts{"Beta", "Gamma", "Alpha"} );
	jobs.board.Reorder("");
	CHECK( jobs.Title() == "Jobs, lowest payment first" );
	CHECK( jobs.Names() == Texts{"Alpha", "Gamma", "Beta"} );
	jobs.board.Reorder("");
	CHECK( jobs.Names() == Texts{"Alpha", "Beta", "Gamma"} );
	jobs.board.Reorder("layer: nearest first");
	CHECK( jobs.Title() == "Jobs, nearest first" );
	// To two of them no way is known, and of those the best paid comes first.
	CHECK( jobs.Names() == Texts{"Alpha", "Beta", "Gamma"} );
}

TEST_CASE( "Enter on a job plans to its first stop, and says where that is if there is no way", "[layer][board]" ) {
	World();
	Loaded saved(THREE);
	Jobs jobs(saved.player);
	CHECK( jobs.Pressed(SDLK_RETURN).starts_with("Land on Home") );
	CHECK( jobs.Pressed(SDLK_DOWN) == "Beta, 900 credits, no known route, east" );
	// Of the end of a job the game writes why on the map.
	CHECK( jobs.Pressed(SDLK_RETURN) == "No way. Beta, 900 credits, no known route, east" );
	CHECK( jobs.Pressed(SDLK_DOWN) == "Gamma, 500 credits, you are here" );
	CHECK( jobs.Pressed(SDLK_RETURN) == "No known route to: unexplored system. Gamma, 500 credits, you are here" );
	CHECK( jobs.Pressed(SDLK_RIGHT) == "unexplored system, no known route, east, stop on Kiosk" );
	CHECK( jobs.Pressed(SDLK_LEFT) == "Gamma, 500 credits, you are here" );
	CHECK( jobs.Pressed('x') == "for the game. Gamma, 500 credits, you are here" );
}

TEST_CASE( "The values of a job come after what the game writes of it, and before the route", "[layer][board]" ) {
	World();
	Loaded saved(THREE);
	Jobs jobs(saved.player);
	jobs.Pressed(SDLK_END);
	jobs.Pressed(SDLK_DOWN);
	Texts said;
	for(const Read::Value &value : jobs.board.Tell({}, Words).values)
		said.push_back(value.text);
	CHECK( said == Texts{"Carry it.", "900 credits", "no known route, east", "No route."} );
}

TEST_CASE( "The missions that the game offers only once are the stories, and come first", "[layer][board]" ) {
	World();
	std::string job = Mission("\trepeat\n");
	job.replace(job.find("name Parcel"), 11, "name Crates");
	std::string hidden = Mission("\tinvisible\n");
	hidden.replace(hidden.find("name Parcel"), 11, "name Secret");
	const Loaded saved(Offered() + job + hidden + Mission());
	std::vector<std::string> names;
	std::vector<Trail::Kind> kinds;
	for(const Trail::Group &group : Board::Lists(saved.player))
		for(const Trail::Place &place : group.places)
		{
			names.push_back(place.mission->DisplayName());
			kinds.push_back(group.kind);
		}
	CHECK( names == std::vector<std::string>{"Errand", "Parcel", "Crates"} );
	CHECK( kinds == std::vector<Trail::Kind>{Trail::Kind::OFFERED, Trail::Kind::STORIES, Trail::Kind::TAKEN} );
}
// #endregion unit tests



} // test namespace
