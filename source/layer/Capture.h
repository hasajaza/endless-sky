/* Capture.h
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
#include "../Point.h"

#include <map>
#include <optional>
#include <string>
#include <vector>

class Color;
class Panel;
class Rectangle;
class RenderBuffer;



// Catches what the game draws at the few functions through which all of it passes, and keeps a picture of every panel
// as it was drawn last. Nothing is recognised here: these are the texts and names that the game draws with.
class Capture {
public:
	// Something is being drawn. For as long as this lives, the pieces in which the game draws it are not caught.
	class Whole {
	public:
		explicit Whole(int &depth);
		Whole(const Whole &) = delete;
		Whole(Whole &&) = delete;
		Whole &operator=(const Whole &) = delete;
		Whole &operator=(Whole &&) = delete;
		~Whole();

	private:
		int &depth;
	};


public:
	// All panels are drawn anew.
	void Begin();
	// What is drawn from now on is on this panel, and in no list of it yet; on none if it is nullptr.
	void On(const Panel *panel);
	// What was drawn before this panel is out of sight: the stars are drawn over it.
	void Cover();
	// The game draws what scrolls into a buffer, and only when it changes; the buffer itself is drawn every frame.
	// What is drawn from now on is in this buffer, in place of what was in it; until nullptr.
	void Into(const RenderBuffer *buffer);
	// All that is in the buffer is drawn here: the part that fits, with this point of the buffer in the middle.
	void Buffer(const RenderBuffer *buffer, const Rectangle &shown, const Point &middle = Point());
	void Forget(const RenderBuffer *buffer);

	[[nodiscard]] Whole Text(const std::string &text, const Point &corner, const Color &color, bool isPlaced = false);
	// An explanation is no part of what stands on the screen.
	[[nodiscard]] Whole Explanation(const std::string &text);
	// This ship lights up, for the button under the pointer works on it.
	void Lit(const std::string &ship);
	void Area(const Rectangle &area, const Color &color);
	void Button(const std::string &label, char key, bool isActive, const Rectangle &area, bool isChosen = false);
	void List(const std::string &name, const Rectangle &area, bool isChosen, const Picture::Count &count = {});
	// The texts and sprites from now on stand in the list with this name, or are about what is chosen there; until none.
	// They are a part of the screen by themselves.
	void About(const std::optional<std::string> &list);
	// The texts from now on stand in the chosen row of that list, or not.
	void Row(bool isChosen);
	void Sprite(const std::string &name, const Rectangle &area, int number = 0);
	void Outline(const std::string &name, const Rectangle &area);
	void Bar(const std::string &name, double value, const Rectangle &area);

	// Nothing if this panel was not drawn.
	const Picture *Of(const Panel *panel) const;
	// What lies under this panel and is in sight beside it, from the top down.
	std::vector<const Picture *> Under(const Panel *panel) const;


private:
	struct Drawn {
		const Panel *panel = nullptr;
		Picture picture;
		// It hides or darkens what lies under it.
		bool isCover = false;
	};


private:
	Picture &Current();
	std::vector<Drawn>::const_iterator Find(const Panel *panel) const;


private:
	// There is always one, for the game also draws outside its panels.
	std::vector<Drawn> pictures{1};
	std::map<const RenderBuffer *, Picture> buffers;
	// The buffer that is being filled.
	Picture *filling = nullptr;
	std::optional<std::string> list;
	bool isRow = false;
	std::size_t section = 0;
	int depth = 0;
};
