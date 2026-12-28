/* Listing.h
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



// The list of the game that is on a picture, if there is one, with its title, the names of its columns and its chosen
// row. The answers in a conversation are such a list too.
class Listing {
public:
	// What stands over a line: the title of the list under it, and the names of the columns.
	struct Heading {
		std::string title;
		std::vector<Picture::Text> columns;
	};


public:
	// The last row of texts over a line. A list that has scrolled goes on behind it, out of sight.
	static std::vector<Picture::Text> Over(const Picture &picture, const Picture::Area &line);
	// The one of these that stands nearest to a text, from side to side: of the names of columns that of its own.
	static const Picture::Text &Nearest(const std::vector<Picture::Text> &names, const Picture::Text &text);
	// The name of the column that a number outside this list stands in, or nothing.
	static std::string ColumnOf(const Picture &picture, const Picture::Text &number);

	// The picture has to stay as long as this.
	Listing(const Picture &picture, const Wording::Words &words);
	// Where each row has its number, as the answers in a conversation have, they can differ in height.
	std::vector<std::vector<Picture::Text>> Numbered() const;
	// What the arrows go through, and the titles over it. The lists that stand beside the one with the chosen row, or on
	// from it, are under a line just as long; without one only the first list has its title said.
	std::vector<Picture::Place> Reached() const;
	// What a click there does, with how many at once.
	std::string UseOf(const Picture::Text &use) const;
	bool IsUse(const Picture::Text &text) const;


private:
	// Where a click can do something with the rows, the arrows go through those that say so, and through those that have
	// a text in each column in which all of these have one: a good that is not for sale here.
	void AddUsable(std::vector<Picture::Place> &rows) const;


public:
	const Picture &picture;
	// Where the caret stands, if there is one: what is typed comes there, and then no row is chosen.
	const Picture::Area *field;
	// The area behind the chosen row, and what is as wide as its list.
	const Picture::Area *chosen;
	const Picture::Area *width;
	// The line over the list; without a chosen row the first line, if there is one.
	const Picture::Area *line;
	Heading heading;
	// What stands in the chosen row, for it can hold more than one row of texts.
	std::vector<std::vector<Picture::Text>> texts;
	// Everything that a click can do with a row of the list; where there is no list, with the screen itself. It stands
	// there between square brackets, "[buy]", but so can the name of a ship: so these are the ones that the data file
	// has words for, and with those words.
	std::vector<Picture::Text> uses;
};
