/* Chart.h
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

#include "Coloring.h"
#include "Picture.h"
#include "Read.h"
#include "Trail.h"
#include "Wording.h"

#include "../SDL.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

class MapDetailPanel;
class System;



// The keys on the map of the game: they go through its places, and have the game do there what a click would.
class Chart : public Course {
public:
	// What a button of the map asks of us.
	enum class Use {
		ORDER,
		MISSIONS,
		SEND,
		CALL_BACK
	};


public:
	// The map opens, at this system if there is one: it was opened for that, or comes from another map.
	void Open(MapDetailPanel &panel, const System *at, const Wording::Words &words);
	void Follow(const Wording::Words &words) override;

	std::optional<std::string> Press(SDL_Keycode key, Uint16 mod, const std::string &refusal,
		const Wording::Words &words) override;
	// A button was pressed; this is the name of the value that the player heard last. What there is to say besides.
	std::string Do(Use use, const std::string &value, const Wording::Words &words);
	Read Tell(const Picture &picture, const Wording::Words &words) const override;
	// The map is coloured by the value with this name, if it can be: that is the one that the player hears.
	void Color(const std::string &value);


private:
	// The groups of the map, with the systems in the order that was asked for.
	std::vector<Trail::Group> Places(const Wording::Words &words) const;
	// Another order of the systems by this value: highest first, lowest first, and nearest first again.
	void Reorder(const std::string &value, const Wording::Words &words);
	// The route goes past all missions, but for those that there is no time for. Where it does not come, and what is
	// asked right here.
	std::string PassAll(const Wording::Words &words);
	std::string Send(const Wording::Words &words);


private:
	MapDetailPanel *panel = nullptr;
	std::unique_ptr<const Coloring> coloring;
	// By which value the systems stand, if not by their distance, and whether the highest comes first.
	std::string order;
	bool isHighest = false;
	// The route that the places were made with.
	std::vector<const System *> plan;
};
