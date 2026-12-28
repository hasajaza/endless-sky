/* Loose.h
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



// One thing that stands on the screen by itself: in no list, on no button, and the title of nothing.
struct Loose {
	// All of them, each part of the screen from top to bottom, but for what is said in another way: that stands in one of
	// these places.
	static std::vector<Loose> In(const Picture &picture, const std::vector<Picture::Place> &said,
		const Wording::Words &words);

	// Its label, if it has one.
	std::string name;
	std::string text;
	Picture::Place place = {};
};
