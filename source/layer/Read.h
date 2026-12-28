/* Read.h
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

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

class Listing;



// What a picture says to somebody who goes through it by ear.
class Read {
public:
	// What the arrows go through on a screen where the game has no list for them.
	struct Thing {
		// This stays the same when the text changes, or when another one comes before it: the key of a button.
		std::string name;
		std::string text;
		// None for a bar.
		char key = '\0';
		bool isActive = true;
		// How full a bar is.
		double value = 0.;
		Picture::Place place = {};
	};

	// One thing to know: about what is chosen, or what else the screen shows. Each paragraph of its text is a line.
	struct Value {
		// The name of its column or its label, if it has one.
		std::string name;
		bool isInRow = false;
		std::string text;
		Picture::Place place = {};
		// It is what the screen is about: the story so far, a question, the description of a planet.
		bool isAbout = false;
		// It stands outside the row, but is about what is chosen there.
		bool isOfRow = false;
		// A button of the screen, last of all: beside a list of the game the arrows do not come there.
		bool isButton = false;
		// It stands on a screen that lies under this one.
		bool isUnder = false;
		// It is only for who asks: that it changed is no news.
		bool isQuiet = false;
		// What the game explains of it, where that does not come up under the pointer.
		std::optional<std::string> explanation = std::nullopt;
		// How many come before it that have the same name. Insert counts them.
		std::size_t number = 0;
	};


public:
	// Of a screen that nobody saw yet.
	Read() = default;
	// Under it lie the others: the player sees them as well, and presses their buttons.
	Read(const Picture &picture, const Wording::Words &words, const std::vector<const Picture *> &under = {});
	// All values come in by this, in front of that one. What has no text is no value.
	void Insert(const std::vector<Value>::const_iterator &before, std::vector<Value> added);
	// Something is so of the chosen row that is not drawn there.
	void AddToRow(const std::string &text);
	// Beside the values of what is chosen comes the same one of another, with that name; its values stand here.
	void Compare(const std::string &name, const Picture &other, const Wording::Words &words);
	// The bars, or where there are none the buttons; but nothing where the game goes through them itself, in a dialog.
	std::span<const Thing> Things() const;


private:
	void AddList(const Listing &listing, const Wording::Words &words);
	void AddOthers(const Picture &picture, const Wording::Words &words);
	// Which row it is, of how many, and how many are chosen if there are more than this one.
	void AddCount(const Picture &picture, const Wording::Words &words);
	void AddLoose(const Picture &picture, const std::vector<Picture::Place> &said, const Wording::Words &words);
	void AddRow(const Listing &listing, const Wording::Words &words);
	void AddField(const Picture &picture, const Picture::Area &field, const Wording::Words &words);
	void MarkAbout(const Picture::Area *chosen);
	void AddShip(const Picture::Sprite &ship, const Wording::Words &words);
	void AddThings(const Picture &picture, const Wording::Words &words);
	void AddUnder(Picture picture, const Wording::Words &words);


public:
	// The page of the screen that the player is on, if it has pages.
	std::string page;
	// What stands over the list that the chosen row is in, how many rows it has if the game draws that, and the names of
	// its other columns.
	std::string title;
	std::string count;
	// The name of that list, where the title is that of a kind in it: then another title is no other page.
	std::string list;
	std::vector<std::string> columns;
	// The row that is chosen, or that none is; and what it begins with, which is its name, and where that stands.
	std::string row;
	std::string thing;
	// What the game explains of it, where that does not come up under the pointer.
	std::string explanation;
	// Which row that is, where the game tells.
	std::string position;
	Picture::Place place = {};
	// Whether the arrows go through a list of the game, and which lists stand beside it; what a key without a button does
	// with the chosen row; and what else can be answered in a conversation.
	bool isList = false;
	std::vector<std::string> others;
	std::vector<std::string> uses;
	std::vector<std::string> answers;
	// The rows that are chosen in those, each by its name, where the game tells what stands in them: for they are seen as
	// well.
	std::vector<Value> aside;
	// What is typed so far, if the keys type something here, and the name of its last sign. Then the field is the row.
	std::optional<std::string> input;
	std::string sign;
	// The button that is chosen in a dialog, or nothing.
	std::string button;
	std::vector<Thing> bars;
	std::vector<Thing> buttons;
	// There is nothing on the screen itself but texts to read.
	bool isText = false;
	// First what else stands in the chosen row, then what the arrows, the title and the buttons do not say.
	std::vector<Value> values;
	// The name of the one that they begin with, if that is not the first.
	std::string first;
};
