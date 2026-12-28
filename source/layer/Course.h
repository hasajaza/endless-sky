/* Course.h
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

#include "Map.h"
#include "Picture.h"
#include "Read.h"
#include "Trail.h"
#include "Wording.h"

#include "../SDL.h"

#include <optional>
#include <string>

class MapPanel;
class Panel;
class System;



// Takes the player through the places on a map of the game: its picture goes along, and the ship is sent there. This is
// the same on every map; what each of them has besides is a class of its own.
class Course {
public:
	Course() = default;
	Course(const Course &) = delete;
	Course(Course &&) = delete;
	Course &operator=(const Course &) = delete;
	Course &operator=(Course &&) = delete;
	virtual ~Course() = default;

	void Close(const MapPanel &map);
	bool IsOn(const Panel *panel) const;
	// The game may have changed what is chosen there by a key of its own: go on from that.
	virtual void Follow(const Wording::Words &words) = 0;
	// The game gives this key to the map. What there is to say besides what then is chosen; or nothing at all if the key
	// is not for us. The refusal is what the game writes on the map.
	virtual std::optional<std::string> Press(SDL_Keycode key, Uint16 mod, const std::string &refusal,
		const Wording::Words &words) = 0;
	// What there is to say of the place where the player is.
	virtual Read Tell(const Picture &picture, const Wording::Words &words) const = 0;
	// Whether what is said there stands on the screen, so that the pointer can find it.
	virtual bool IsDrawn() const;


protected:
	void Open(MapPanel &map);
	// Where the player is among the places.
	Trail &Way();
	const Trail &Way() const;
	// The places of this map, as the player may know them.
	Map Asked(const Wording::Words &words) const;
	// Whether this key goes through the places. Then the picture went along.
	bool Walk(SDL_Keycode key, Uint16 mod, const Wording::Words &words);
	void Look(const System *system) const;
	// Whether the player is there, and no route leads to it. During a jump one leads back.
	bool IsHere(const System &system) const;
	// The route goes to where the player is, or with Shift from its end on to there. Why not, if it does not: the game
	// writes on the map why no route goes to the system that is chosen there, if that is so.
	std::string Go(bool isAdded, const std::string &refusal, const Wording::Words &words);

	// What there is to say of the place where the player is; of what the map draws only the buttons.
	Read TellPlace(const Picture &picture, const Wording::Words &words) const;
	// The nearest of these places, and how many there are.
	std::string Nearest(const Trail::Group &group, const Wording::Words &words) const;
	// The same for every place: where the player is, and the route.
	void AddRoute(Read &now, const Wording::Words &words) const;
	// The colours of the map in words, as the game draws them beside it.
	static std::string Legend(const Picture &picture);


protected:
	// The name of the value that tells the route.
	static constexpr const char *ROUTE = "layer: route group";


private:
	MapPanel *map = nullptr;
	Trail trail;
};
