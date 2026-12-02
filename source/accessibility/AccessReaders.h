/* AccessReaders.h
Copyright (c) 2026 by the Endless Sky Accessibility contributors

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

#include "AccessReader.h"

#include <cstdint>
#include <memory>
#include <string>

class Panel;
class Rectangle;



// Factories for the readers of each group of screens. Each returns nullptr if
// the panel is not one of its types.
std::unique_ptr<AccessReader> CreateMenuReader(Panel &panel, const std::string &id);
std::unique_ptr<AccessReader> CreateDialogReader(Panel &panel, const std::string &id);
std::unique_ptr<AccessReader> CreatePlanetReader(Panel &panel, const std::string &id);
std::unique_ptr<AccessReader> CreateShopReader(Panel &panel, const std::string &id);
std::unique_ptr<AccessReader> CreateMapReader(Panel &panel, const std::string &id);
std::unique_ptr<AccessReader> CreateInfoReader(Panel &panel, const std::string &id);

// Shared helpers for readers.
namespace AccessText {
	// The captured line of screen text closest to the given y coordinate.
	std::string LineAt(const Panel &panel, double y, double tolerance = 8.);
	// The captured text inside the given screen area, left to right.
	std::string TextIn(const Panel &panel, const Rectangle &area);
	// Lines of a long text, split at paragraph breaks.
	std::vector<std::string> Paragraphs(const std::string &text);
	// True if the key is one that types text.
	bool IsTypingKey(int32_t key);
	// Describe a key press inside a text field (character typed or deleted).
	std::string EchoEdit(const std::string &before, const std::string &after);
	// How a single character is spoken in a text field ("space", "cap A").
	std::string CharName(char c);
}



// A caret for the game's text fields, which can only add or delete at the end:
// Left, Right, Home and End move it, Backspace and Delete remove a character at
// it, and text the game typed at the end is moved to it.
class AccessTextField {
public:
	// Before the game sees a key. Returns true if the key was handled here; then
	// `text` holds the new text (if it changed) and `speech` what to say.
	bool PreKey(int32_t key, uint16_t mod, std::string &text, std::string &speech);
	// After the game handled a key, with the text from before it. Returns true
	// if the text had to change (typed in the middle); then `text` holds it.
	bool PostKey(const std::string &before, std::string &text);
	// Forget the caret, for example when another field gets the focus.
	void Reset();

private:
	void Sync(const std::string &text);

private:
	size_t caret = 0;
	std::string seen;
	bool known = false;
};
