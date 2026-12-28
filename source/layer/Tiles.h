/* Tiles.h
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

#include "Picture.h"
#include "Wording.h"

#include <string>
#include <vector>



// A screen of which the game tells what stands in the list with the keys, and what is about its chosen row. In the
// shops the rows are tiles, and the chosen one is a picture whose name says so; elsewhere it has an area behind it. Of
// the other rows and lists nothing is left: the player reaches them with the arrows, or with keys of their own.
class Tiles {
public:
	Tiles(const Picture &picture, const Wording::Words &words);
	// Beside the large tile with the name of the chosen one stand small ones without: what stands on that one is about it
	// as well, and there the game explains it. If more are chosen, of how many each is so.
	void AddIcons(std::string &name, Picture::Place &place, const Picture &picture, const Picture::Area &chosen,
		const Wording::Words &words) const;


private:
	// The names of the columns belong to the list as well: they stand over a line as wide as its rows.
	void AddColumns(const Picture &picture);


public:
	// Otherwise the list is the whole screen, and the others are empty.
	bool isTold = false;
	Picture list;
	Picture about;
	Picture rest;
	// What stands over the tiles: their kind, and how many there are.
	std::vector<Picture::Text> over;
};
