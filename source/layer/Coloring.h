/* Coloring.h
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

#include "../Color.h"
#include "Wording.h"

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class Government;
class MapDetailPanel;
class System;



// What the colours of the map tell of a system, in words: each way in which the game can colour it is one value of
// every system at once. And what else is seen there: the ships and outfits of the player, the region, the stars.
class Coloring {
public:
	struct Shade {
		std::string name;
		std::string text;
		// By this the systems can be put in an order. Not all of them have a height.
		std::optional<double> height = std::nullopt;
	};


public:
	explicit Coloring(MapDetailPanel &map);

	std::vector<Shade> Of(const System &system, const Wording::Words &words) const;
	// How high the value with this name is there, if it has a height.
	std::optional<double> Height(const System &system, const std::string &name) const;
	// How friendly this government is, in the same words as a system of it.
	std::string Standing(const Government &government, const Wording::Words &words) const;
	// The name of what the map is coloured by now; and have it coloured by the one with this name, if there is one.
	std::string Now() const;
	void Set(const std::string &name) const;


private:
	// The colours of a legend with the names of our words for them, from low to high.
	using Legend = std::vector<std::pair<std::string, Color>>;


private:
	// By the way in which the map is coloured: those of which the game keeps the rule for itself, so that only the colour
	// of a system tells what it has.
	static std::map<int, Legend> Legends();
	static std::size_t Nearest(const Legend &legend, const Color &color);

	Shade Colored(int mode, const System &system, const Wording::Words &words) const;
	void AddGoods(std::vector<Shade> &shades, const System &system, const Wording::Words &words) const;
	void AddShops(std::vector<Shade> &shades, const System &system, const Wording::Words &words) const;
	void AddOwn(std::vector<Shade> &shades, const System &system, const Wording::Words &words) const;


private:
	MapDetailPanel *map;
	std::map<int, Legend> legends;
	// Which of the colours of a legend a system has.
	std::map<std::pair<int, const System *>, std::size_t> found;
};
