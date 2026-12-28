/* Market.h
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

#include "Course.h"

#include "Picture.h"
#include "Read.h"
#include "Trail.h"
#include "Wares.h"
#include "Wording.h"

#include "../SDL.h"

#include <optional>
#include <string>
#include <vector>

class MapOutfitterPanel;
class MapSalesPanel;
class MapShipyardPanel;
class System;



// The keys on the maps of the shops. Up and down go through the articles, and that is a list of the game; from one of
// them the way goes to the places where it is, as on the map itself, and back.
class Market : public Course {
public:
	// What a button of the map asks of us.
	enum class Use {
		FILTER,
		COMPARE,
		FIND
	};


public:
	// One of these two is the map that opens.
	void Open(MapSalesPanel &panel, const MapOutfitterPanel *outfits, const MapShipyardPanel *ships,
		const Wording::Words &words);
	// The game may have chosen another article: then its places are other ones.
	void Follow(const Wording::Words &words) override;

	std::optional<std::string> Press(SDL_Keycode key, Uint16 mod, const std::string &refusal,
		const Wording::Words &words) override;
	// What there is to say of a button that was pressed.
	std::string Do(Use use, const Wording::Words &words);
	// What there is to say of the article or the place where the player is.
	Read Tell(const Picture &picture, const Wording::Words &words) const override;
	// Of the list of the game, and not of the places.
	bool IsDrawn() const override;


private:
	Wares::Article Chosen() const;
	void Renew(const Wording::Words &words);
	bool HasPlaces() const;
	// To the first article of the next kind, or of the one before.
	void ChooseKind(bool isNext);
	// No article: every shop, and what the system of the player has.
	void ChooseAll();
	void Enter();
	void Leave();
	// The next of these: everything, only what the chosen system sells, only what the player has there. One with nothing
	// in it is passed over. Whether there is another one.
	bool Filter();
	// The route goes to the first of the places, and the player stays in the list. What there is to say of it.
	std::string GoToNearest(bool isAdded, const Wording::Words &words);

	// Which part of all articles the list has.
	std::string Page(const Wording::Words &words) const;
	void AddPlaces(Read &now, const std::string &legend, const Wording::Words &words) const;


private:
	MapSalesPanel *panel = nullptr;
	const MapOutfitterPanel *outfits = nullptr;
	const MapShipyardPanel *ships = nullptr;
	// The article that these places are of, each kind with the nearest first.
	Wares::Article article;
	std::vector<Trail::Group> groups;
	// The system that the list was about before the player went to the places; or nothing in the list.
	const System *before = nullptr;
};
