/* test_market.cpp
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
#include "../../../../source/layer/Market.h"

// ... and any system includes needed for the test file.
#include "../../../../source/GameData.h"
#include "../../../../source/layer/Layer.h"
#include "../../../../source/MapOutfitterPanel.h"
#include "pilot.h"
#include "../../../../source/PlayerInfo.h"
#include "saved.h"
#include "screens.h"
#include "../../../../source/layer/Wording.h"

#include <memory>
#include <string>

namespace { // test namespace

// #region mock data
// The map of the outfitters, opened in a saved game by who has been in every system with a shop.
struct Shops : Loaded {
	Shops()
		: market(Layer::Get().market)
	{
		for(const char *name : {"Here", "Bazaar", "Corner"})
			player.Visit(*GameData::Systems().Get(name));
		panel = std::make_unique<MapOutfitterPanel>(player);
	}

	std::string Pressed(SDL_Keycode key)
	{
		const std::string text = market.Press(key, KMOD_NONE, "No way.", Words).value_or("for the game");
		return Wording::Sentences({text, Now()});
	}

	std::string Now() const
	{
		const Read now = market.Tell({}, Words);
		return Wording::Sentences({now.page, now.title, now.row});
	}


	std::unique_ptr<MapOutfitterPanel> panel;
	Market &market;
};
// #endregion mock data



// #region unit tests
TEST_CASE( "From the articles the way goes to the places with a shop, and back", "[layer][market]" ) {
	World();
	Shops shops;
	CHECK( shops.Now() == "Map of outfits" );
	CHECK( shops.Pressed(SDLK_DOWN) == "for the game. Map of outfits" );
	CHECK( shops.Pressed(SDLK_RIGHT) == "Map of outfits. Outfitters. Bazaar, no known route, east, Stall, Booth" );
	const std::string corner = "Map of outfits. Outfitters. Corner, no known route, east, Kiosk";
	CHECK( shops.Pressed(SDLK_DOWN) == corner );
	CHECK( shops.Pressed(SDLK_RIGHT).ends_with("Planets in Corner. Kiosk, friendly, outfitter, not yet visited") );
	CHECK( shops.Pressed(SDLK_LEFT) == corner );
	CHECK( shops.Pressed(SDLK_RETURN) == "No way. " + corner );
	CHECK( shops.Pressed(SDLK_LEFT) == "Map of outfits" );
	// From the articles it goes to the nearest.
	CHECK( shops.Pressed(SDLK_RETURN) == "No known route to: Bazaar. Map of outfits" );
}

TEST_CASE( "The list is about all articles, or about what is for sale where the player looks", "[layer][market]" ) {
	World();
	Shops shops;
	CHECK( shops.market.Do(Market::Use::FILTER, Words) == "Nothing for sale and nothing of yours in Here." );
	shops.Pressed(SDLK_RIGHT);
	CHECK( shops.market.Do(Market::Use::FILTER, Words).empty() );
	CHECK( shops.Now() == "Outfits for sale in Bazaar" );
	CHECK( shops.market.Do(Market::Use::FILTER, Words).empty() );
	CHECK( shops.Now() == "Map of outfits" );
	CHECK( shops.Pressed(SDLK_HOME) == "Map of outfits" );
}
// #endregion unit tests



} // test namespace
