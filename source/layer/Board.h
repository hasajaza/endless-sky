/* Board.h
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

#include "Course.h"

#include "Picture.h"
#include "Read.h"
#include "Trail.h"
#include "Wording.h"

#include "../SDL.h"

#include <optional>
#include <string>
#include <vector>

class Mission;
class MissionPanel;
class PlayerInfo;



// The keys on the job board. The jobs on offer and the missions of the player are the first places there, and from each
// of them the way goes on over the map.
class Board : public Course {
public:
	// It opens at the first of them, or at what the game has selected.
	void Open(MissionPanel &panel, bool isAtTop);
	// The game may have selected another one, or have others now.
	void Follow(const Wording::Words &words) override;

	std::optional<std::string> Press(SDL_Keycode key, Uint16 mod, const std::string &refusal,
		const Wording::Words &words) override;
	// Another order of the jobs, by the value with this name if the game has an order for it, or else by the payment: the
	// best first, the worst first, and by their names again.
	void Reorder(const std::string &value);
	Read Tell(const Picture &picture, const Wording::Words &words) const override;
	// The jobs on offer, and the missions of the player.
	static std::vector<Trail::Group> Lists(const PlayerInfo &player);
	// How much room there is for more, and what else the map tells beside the lists.
	static std::vector<Read::Value> Room(const Picture &picture, const Wording::Words &words);


private:
	void Renew(bool isAtTop);
	// The route goes to the first stop of what is chosen in the list, or to its end. What there is to say of it.
	std::string GoFromList(bool isAdded, const std::string &refusal, const Wording::Words &words);
	void Select();

	// In which order the jobs stand, if not by their names.
	std::string Order(const Wording::Words &words) const;
	void AddValues(Read &now, const Wording::Words &words) const;


private:
	MissionPanel *panel = nullptr;
	// What the lists had when the places were made, and what was selected then.
	std::vector<Trail::Group> groups;
	const Mission *selected = nullptr;
};
