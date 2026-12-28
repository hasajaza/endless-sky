/* Reader.h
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

#include "Read.h"

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>



// Follows one screen for as long as it is there. It finds what is new, so that this is said and nothing twice; and
// it keeps the place in the values, and in the things where the game has no list for the arrows.
class Reader {
public:
	// The screen comes on top, with this name; it may have been there before.
	void Open(const std::string &screen);
	// The game got a key that does something. What comes of it is said, and if that is nothing then this.
	void Ask(const std::string &refusal);
	// It got one that only moves: if another row stands there now, it is another one also when it has the same name. Its
	// place tells that only after an arrow, for the other keys can scroll the rows themselves.
	void Move(bool isArrow);
	// To be called with every picture of it. What there is to say now, as one text.
	// Something else may have been said since the key, such as a message of the game: then that is what came of it.
	std::string Step(const Read &now, bool isAnswered = false);
	// Where the player is, what is chosen, and what else can be answered here.
	std::string Where(const Read &now);

	// Go to the next thing or to the one before it. Its text, or nothing at the end.
	std::string Go(const Read &now, bool isForward);
	// The thing that this led to, or nothing.
	const Read::Thing *At(const Read &now) const;

	// Go to the next value of what is chosen and of the screen, or to the one before it, one paragraph at a time. Its
	// text, or nothing at the end; before the first one comes the whole of what is chosen.
	std::string Value(const Read &now, bool isForward);

	// The value that stays while the player goes through the things, if there is one.
	const std::optional<Read::Value> &Staying() const;

	// Where that stands which was said last: the value, or else what is chosen; or nothing.
	const Picture::Place *Place(const Read &now) const;
	// What the game explains of what was said last, if that comes with it.
	std::string Explanation(const Read &now) const;
	// Whether that is a value of what is chosen that stands beside the list: there it can lie behind other things.
	bool IsBehind() const;


private:
	struct State {
		std::string page;
		std::string title;
		// The row that the game has chosen, or the thing in our list.
		std::string chosen;
		// The name of that row.
		std::string thing;
		std::string button;

		bool operator==(const State &) const = default;
	};


private:
	// What there is to say of the screen as it stands there now.
	State Now(const Read &now) const;
	// The value that is kept as it is among these, or the end.
	std::vector<Read::Value>::const_iterator Kept(const std::vector<Read::Value> &among) const;
	// The one of its paragraphs that is said next.
	std::string Paragraph(const Read &now);
	// What there is to say of it that was not said yet.
	std::string News(const Read &now, const State &state);
	// The name of the screen when it comes on top, and its page and title if they are new, with how many rows there are.
	std::string Heading(const State &state, const std::string &count) const;
	// What is new in the text that the screen is about: all of it when the player comes there. Then the values go on
	// from its first paragraph.
	std::string About(const Read &now);
	// What to say of the row that was chosen in place of another: with the value that is kept, only that one.
	std::string Other(const Read &now);
	// What to say of the row that a key has changed.
	std::string Changed(const Read &now) const;
	// A clock runs: count how often a value with a name changes while no key was pressed.
	void Watch(const Read &now);
	// What to say of all else that stands outside the row.
	std::string Beside(const Read &now, bool isOther, bool isSamePage);


private:
	std::string name;
	bool isNew = false;
	// The name of the thing.
	std::string at;
	// The value that was said last, and which of its paragraphs. It stays when another row is chosen.
	std::optional<Read::Value> kept;
	std::size_t paragraph = 0;
	// The values go on with that one itself: it was said together with others, or something was typed since.
	bool isFirst = false;
	// Not if the whole of what is chosen was said after it.
	bool isKeptLast = false;

	// What to say if nothing comes of the key that the game was given; nothing once the answer to it was said. And how
	// many pictures are still to come before all is there that a key or another screen brings, for the first is from
	// before.
	std::optional<std::string> asked;
	int wait = 0;
	bool isMoved = false;
	bool isArrow = false;

	// The picture that was said last, and what there was to say of it.
	Read told;
	State said;
	// How often a value changed by itself. One that did so more than once is no news.
	std::map<std::string, int> changes;
	// Where that one of these stands that was said last, if nothing was said after it.
	std::optional<Picture::Place> asideAt;
	// That of the picture before this one.
	State last;
};
