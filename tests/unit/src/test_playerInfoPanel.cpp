/* test_playerInfoPanel.cpp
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
#include "../../../source/PlayerInfoPanel.h"

// ... and any system includes needed for the test file.
#include "../../../source/GameData.h"
#include "layer/pilot.h"
#include "../../../source/Planet.h"
#include "../../../source/PlayerInfo.h"
#include "../../../source/SDL.h"
#include "../../../source/Ship.h"
#include "../../../source/UI.h"

#include <memory>

namespace { // test namespace

// #region mock data
void Press(UI &ui, SDL_Keycode key, Uint16 mod = KMOD_NONE)
{
	SDL_Event event{};
	event.type = SDL_KEYDOWN;
#ifdef ES_USE_SDL3
	event.key.key = key;
	event.key.mod = mod;
#else
	event.key.keysym.sym = key;
	event.key.keysym.mod = mod;
#endif
	ui.Handle(event);
}
// #endregion mock data



// #region unit tests
TEST_CASE( "Sorting the fleet keeps all selected ships selected, the flagship among them", "[PlayerInfoPanel]" ) {
	World();
	Pilot pilot;
	// By their names the flagship, that always comes first, stands between them.
	const std::shared_ptr<Ship> after = pilot.Escort("Zircon");
	const std::shared_ptr<Ship> before = pilot.Escort("Agate");
	const std::shared_ptr<Ship> other = pilot.Escort("Basalt");
	pilot.player.SetPlanet(GameData::Planets().Get("Home"));
	UI ui;
	ui.Push(std::make_shared<PlayerInfoPanel>(pilot.player));
	ui.StepAll();
	Press(ui, SDLK_DOWN);
	Press(ui, SDLK_DOWN, KMOD_LSHIFT);
	Press(ui, SDLK_DOWN, KMOD_LSHIFT);
	Press(ui, 'r');
	// This parks what is selected.
	Press(ui, 'k');
	CHECK( before->IsParked() );
	CHECK( after->IsParked() );
	CHECK_FALSE( other->IsParked() );
	Press(ui, 'v');
	CHECK( pilot.player.Ships()[1] == before );
	CHECK( pilot.player.Ships()[2] == other );
	CHECK( pilot.player.Ships()[3] == after );
}
// #endregion unit tests



} // test namespace
