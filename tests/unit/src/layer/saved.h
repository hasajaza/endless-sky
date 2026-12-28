/* saved.h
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

#pragma once

#include "../../../../source/Engine.h"
#include "../../../../source/GameData.h"
#include "../../../../source/PilotProfile.h"
#include "../../../../source/PlayerInfo.h"
#include "../../../../source/Ship.h"

#include <filesystem>
#include <fstream>
#include <memory>
#include <random>
#include <string>



// A mission that ends on the planet of the system "Here", with what else it asks.
inline std::string Mission(const std::string &more = {}, const std::string &destination = "Home")
{
	return "mission Parcel\n\tname Parcel\n\tuuid 8fdba276-5761-4c5c-b2fb-27881ebb9bac\n\tdestination "
		+ destination + "\n" + more;
}

// A job on offer, that leads to that planet.
inline std::string Offered(const std::string &more = {}, const std::string &destination = "Home")
{
	return "\"available job\" Errand\n\tname Errand\n\tuuid 8fdba276-5761-4c5c-b2fb-27881ebb9bad\n\tjob\n"
		"\tdestination " + destination + "\n" + more;
}

// Somebody whom that mission is about, in this system: by default an enemy to find.
inline std::string Somebody(const std::string &what, const std::string &system,
	const std::string &government = "Pirate", const std::string &personality = "target",
	const std::string &category = "Interceptor")
{
	return "\tnpc\n\t\t" + what + "\n\t\tgovernment " + government + "\n\t\tpersonality " + personality
		+ "\n\t\tship Raider\n\t\t\tname Abaddon\n\t\t\tsprite ship/raider\n"
		"\t\t\tattributes\n\t\t\t\tcategory " + category + "\n\t\t\t\tmass 100\n\t\t\t\tdrag 2\n\t\t\t\thull 1000\n"
		"\t\t\t\tbunks 1\n\t\t\tcrew 1\n\t\t\thull 1000\n\t\t\tsystem " + system + "\n";
}

// A saved game with this in it, that goes on in space.
struct Loaded {
	explicit Loaded(const std::string &more = {}) : engine(player)
	{
		const std::filesystem::path file = std::filesystem::temp_directory_path()
			/ ("endless sky saved " + std::to_string(std::random_device()()) + ".txt");
		std::ofstream(file) << "pilot Ann Test\ndate 16 11 3013\nsystem Here\nplanet Home\n"
			"start Test\n\tsystem Here\n\tplanet Home\n" << more;
		const auto pilot = std::make_shared<PilotProfile>();
		pilot->SetIdentifier("saved");
		player.Load(file, pilot);
		std::filesystem::remove(file);
		player.SetPlanet(nullptr);
		player.Accounts().AddCredits(1234567);
		player.BuyShip(GameData::Ships().Get("Test"), "Pebble");
		player.Flagship()->Recharge();
	}

	// The ships of its missions come as well. Who has not moved yet is not there for anybody.
	void Place()
	{
		engine.Place();
		player.Flagship()->Place();
		engine.Go();
		engine.Wait();
		engine.Step(true);
	}


	PlayerInfo player;
	Engine engine;
};
