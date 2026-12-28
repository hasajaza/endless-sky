/* universe.h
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

#include "../../../../source/PlayerInfo.h"
#include "../../../../source/image/SpriteLoadManager.h"
#include "../../../../source/TaskQueue.h"
#include "../../../../source/UniverseObjects.h"

#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <vector>



// One whose conditions are all nothing, for as long as they can be asked.
inline const PlayerInfo &Nobody()
{
	static const PlayerInfo player;
	return player;
}

// The data files of the layer and of the messages, loaded as the game does it, and this; nothing else of what it loads.
// The conditions in them are asked of this player.
inline void Load(UniverseObjects &universe, const std::string &more = {},
	const PlayerInfo &player = Nobody())
{
	const std::filesystem::path folder = std::filesystem::temp_directory_path()
		/ ("endless sky test_layer " + std::to_string(std::random_device()()));
	std::filesystem::create_directories(folder / "data");
	for(const char *name : {"keys.txt", "layer.txt", "messages.txt"})
		std::filesystem::copy_file(std::filesystem::path("../data/_ui") / name, folder / "data" / name);
	std::ofstream(folder / "data" / "more.txt") << more;
	const std::vector<std::filesystem::path> sources = {folder};
	TaskQueue queue;
	SpriteLoadManager::Init(queue, {});
	universe.Load(queue, sources, player, nullptr).wait();
	std::filesystem::remove_all(folder);
}
