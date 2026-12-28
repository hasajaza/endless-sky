/* Picture.h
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

#include <functional>
#include <optional>
#include <string>
#include <vector>



// What is drawn on one screen, as plain data, and where it stands. Capture fills it, and Read and the parts before that
// read it. All of it stands in the order in which it was drawn, and its place is that of its top left corner.
struct Picture {
	struct Place {
		double x = 0.;
		double y = 0.;
		double width = 0.;
		double height = 0.;

		// From the left to the right side. The font rounds the place of a text, the rest is not rounded.
		bool SpansX(double at) const;
		bool SpansY(double at) const;
		double MiddleY() const;
	};

	struct Text {
		// In whole points, as the font draws it.
		double x = 0.;
		double y = 0.;
		// From 0 to 1. What is chosen or can be used is often only brighter than the rest.
		double brightness = 0.;
		// Empty where the interface has a place for something that is not there now.
		std::string text;
		// Not if it begins where a list that scrolls does not show it.
		bool isInSight = true;
		// The name of the list that it stands in, or whose chosen row it is about, where the game tells that.
		std::optional<std::string> list = std::nullopt;
		// It stands in the chosen row there.
		bool isChosen = false;
		// The name of its colour in the data of the game, if it has one.
		std::optional<std::string> color = std::nullopt;
		// The part of the screen that it stands in, where the game tells: side by side in two of them is no row.
		std::size_t section = 0;

		bool IsLabel() const;
	};

	// Filled with a colour, by the name that it has in the data of the game. The chosen row of a list has one behind it,
	// and that may be a black one.
	struct Area : Place {
		std::string color;

		// A heading stands on a line, and the list under it is as wide as that line.
		bool IsLine() const;
	};

	// Its place is that of its label, which is one of the texts as well. Some have none, but a picture to click on.
	struct Button : Place {
		std::string label;
		// None in a dialog: there one button is chosen, and the key that confirms presses that one.
		char key = '\0';
		bool isActive = true;
		// Or, if it has a key: the player is on the page that it leads to.
		bool isChosen = false;
	};

	// Which row has the keys, how many there are, and how many are chosen; 0 where the game does not tell.
	struct Count {
		int number = 0;
		int rows = 0;
		int chosen = 0;
	};

	// The place of a list, by the name that the interface has for it. Only where there are more of them, or where nothing
	// is chosen at first, for then nothing that is drawn tells what the arrows go through.
	struct List : Place {
		std::string name;
		bool isChosen = false;
		Count count = {};

		// Also what has scrolled out of sight over it.
		bool Holds(double atX, double atY) const;
	};

	struct Sprite : Place {
		std::string name;
		// As that of a text.
		std::optional<std::string> list = std::nullopt;
		// Which one of its kind it is, where the game tells.
		int number = 0;
	};

	// A bar or a ring, and how full it is: from 0 to 1.
	struct Bar : Place {
		std::string name;
		double value = 0.;
	};


	// The texts as they stand on the screen: from top to bottom the rows, in each from left to right. The game draws
	// what belongs to one row at exactly the same height; what differs a little stands in another list beside it.
	static std::vector<std::vector<Text>> Rows(std::vector<Text> texts);
	// The rows of those texts for which this is so, without the empty ones.
	std::vector<std::vector<Text>> RowsOf(const std::function<bool(const Text &)> &is) const;
	// What stands in the list with this name, or in what the game draws beside its lists under a name of ours.
	std::vector<Text> TextsIn(const std::string &name) const;
	// The list that the arrows go through, or nothing where the game does not say so.
	const List *ChosenList() const;


	std::vector<Text> texts;
	std::vector<Area> areas;
	std::vector<Button> buttons;
	std::vector<List> lists;
	std::vector<Sprite> sprites;
	// Ships of which only the outline is drawn.
	std::vector<Sprite> outlines;
	std::vector<Bar> bars;
	// What the game explains of the thing under the pointer, or nothing, and which ships light up for it.
	std::string explanation;
	std::vector<std::string> lit;
};
