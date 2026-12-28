/* Wording.h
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
#include <map>
#include <string>
#include <vector>



// How a text that is drawn becomes one that is said.
class Wording {
public:
	// Words of ours, by their name in the data file and with these places filled in; nothing if it has none.
	using Words = std::function<std::string(const std::string &name, const std::map<std::string, std::string> &places)>;


public:
	// The game shortens a large one, with a letter at the end: 74.746M. So many times a number is one as well: 58 x 1.
	static bool IsNumber(const std::string &text);
	// Without the underscores, and with one space between two words.
	static std::string Bare(const std::string &line);
	// As it is seen, with each paragraph on a line: an underscore only marks the letter after it. Between paragraphs
	// stands a blank line, and where there is none every line is one, unless it goes on with a small letter. A line that
	// begins with a tab is always one, for so the game draws the first line of a paragraph.
	static std::string Plain(const std::string &text);
	static std::vector<std::string> Paragraphs(const std::string &plain);
	// Signs that stand by themselves, or one between quotes, become their name: a screen reader leaves most of them out.
	static std::string Named(std::string text, const Words &words);
	// One text of all that is not empty: of things that stand by themselves, and of the parts of one thing.
	static std::string Sentences(const std::vector<std::string> &parts);
	static std::string Together(const std::vector<std::string> &parts);
};
