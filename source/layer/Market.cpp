/* Market.cpp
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

#include "Market.h"

#include "Around.h"
#include "Keys.h"
#include "../MapOutfitterPanel.h"
#include "../MapShipyardPanel.h"
#include "../PlayerInfo.h"
#include "../System.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <utility>

using namespace std;

namespace {
	// The names of the values that tell where an article is, in the order of its groups.
	const array NAMES = {"layer: for sale", "layer: mined", "layer: in storage"};
}



void Market::Open(MapSalesPanel &panel, const MapOutfitterPanel *outfits, const MapShipyardPanel *ships,
	const Wording::Words &words)
{
	this->panel = &panel;
	this->outfits = outfits;
	this->ships = ships;
	Course::Open(panel);
	before = nullptr;
	Renew(words);
}



bool Market::IsDrawn() const
{
	return !before;
}



void Market::Follow(const Wording::Words &words)
{
	if(Chosen() == article)
		return;
	if(before)
		Leave();
	Renew(words);
}



optional<string> Market::Press(SDL_Keycode key, Uint16 mod, const string &refusal, const Wording::Words &words)
{
	const Keys::Way way = Keys::WayOf(key, mod);
	if(before)
	{
		if(way == Keys::Way::ENTER)
			return Go(mod & KMOD_SHIFT, refusal, words);
		if(way != Keys::Way::LEFT || Way().Inside())
			return Walk(key, mod, words) ? optional<string>(string()) : nullopt;
		Leave();
		return string();
	}
	const Keys::Leap leap = Keys::LeapOf(key, mod);
	if(leap != Keys::Leap::NONE)
	{
		if(leap == Keys::Leap::HOME)
			ChooseAll();
		else
			ChooseKind(leap == Keys::Leap::NEXT);
		return string();
	}
	if((way != Keys::Way::RIGHT && way != Keys::Way::ENTER) || !HasPlaces())
		return nullopt;
	Enter();
	return way == Keys::Way::ENTER ? GoToNearest(mod & KMOD_SHIFT, words) : string();
}



string Market::Do(Use use, const Wording::Words &words)
{
	switch(use)
	{
	case Use::FILTER:
		return Filter() ? string() : words("layer: nothing there",
			{{"<system>", Around::NameOf(*panel->selectedSystem, panel->player, words)}});
	case Use::COMPARE:
		return panel->compare < 0 ? words("layer: not compared", {})
			: words("layer: compared", {{"<name>", Wares(panel->player, article).Name()}});
	default:
		// The game looks in its list, and that is about the system of the place now.
		if(before)
			Leave();
		return {};
	}
}



Read Market::Tell(const Picture &picture, const Wording::Words &words) const
{
	const PlayerInfo &player = panel->player;
	const Wares wares(player, article);
	if(before)
	{
		Read now = TellPlace(picture, words);
		// All of it is new at each place, also where a value of the article stays.
		now.row = now.thing = Wording::Together({now.row, wares.About(Way().Here(), Way().At(), words)});
		now.page = Page(words);
		// From the first places it goes back to the articles.
		if(!Way().Inside())
			now.uses.push_back(words("layer: out", {}));
		return now;
	}
	// The rings in the legend tell nothing.
	Picture shown = picture;
	shown.bars.clear();
	Read now(shown, words);
	now.page = Page(words);
	const Wares::Article other = outfits ? Wares::Article{false, outfits->compare}
		: Wares::Article{true, nullptr, ships->compare};
	if(panel->compare >= 0 && !(other == article))
	{
		Picture compared;
		compared.texts = picture.TextsIn("compared");
		now.Compare(Wares(player, other).Name(), compared, words);
	}
	AddPlaces(now, Legend(picture), words);
	// What a key changes there it says itself.
	for(Read::Value &value : now.values)
		value.isQuiet = value.isOfRow;
	const System &system = *panel->selectedSystem;
	if(!wares.Name().empty() && !panel->onlyShowSoldHere && wares.IsSold(system))
		now.AddToRow(words("layer: sold in", {{"<system>", Around::NameOf(system, player, words)}}));
	return now;
}



Wares::Article Market::Chosen() const
{
	return outfits ? Wares::Article{false, outfits->selected} : Wares::Article{true, nullptr, ships->selected};
}



void Market::Renew(const Wording::Words &words)
{
	article = Chosen();
	groups = Wares(panel->player, article).Places();
	for(Trail::Group &group : groups)
		Asked(words).Sort(group.places);
}



bool Market::HasPlaces() const
{
	return !ranges::all_of(groups, [](const Trail::Group &group) { return group.places.empty(); });
}



void Market::ChooseKind(bool isNext)
{
	const auto &headers = panel->headers;
	// Some have no articles.
	const auto After = [&headers](int index) {
		return ranges::upper_bound(headers, index, {}, &MapSalesPanel::Header::first); };
	const auto next = After(panel->selected);
	if(isNext && next != headers.end() && cmp_less(next->first, panel->zones.size()))
		panel->Choose(next->first);
	else if(!isNext && next != headers.begin() && prev(next)->first)
		panel->Choose(prev(After(prev(next)->first - 1))->first);
}



void Market::ChooseAll()
{
	Look(&panel->playerSystem);
	panel->Select(panel->selected = -1);
	panel->scroll = 0.;
}



void Market::Enter()
{
	before = panel->selectedSystem;
	Way().Open(groups);
	Look(Way().At().system);
}



void Market::Leave()
{
	Look(before);
	before = nullptr;
}



bool Market::Filter()
{
	const Wares all(panel->player, {article.isShip});
	const System &system = *panel->selectedSystem;
	// Among the places it is about the one where the player is, and first about what that is there for.
	const bool isAnew = before;
	const Trail::Kind kind = isAnew ? Way().Here().kind : Trail::Kind::FOR_SALE;
	const bool isKept = kind == Trail::Kind::STORED || kind == Trail::Kind::PARKED;
	const bool wasSold = !isAnew && panel->onlyShowSoldHere;
	const bool wasKept = !isAnew && panel->onlyShowStorageHere;
	const bool toKept = !wasKept && all.IsKept(system) && (wasSold || isKept || !all.IsSold(system));
	const bool toSold = !toKept && !wasSold && !wasKept && all.IsSold(system);
	if(!toSold && !toKept && !wasSold && !wasKept)
		return false;
	before = nullptr;
	panel->Show(toSold, toKept);
	return true;
}



string Market::GoToNearest(bool isAdded, const Wording::Words &words)
{
	const System &nearest = *Way().At().system;
	const string where = Nearest(Way().Here(), words);
	const string text = Go(isAdded,
		words("layer: no way to", {{"<names>", Around::NameOf(nearest, panel->player, words)}}), words);
	Leave();
	// Where the player is no route leads to.
	return text.empty() && IsHere(nearest) ? where : text;
}



string Market::Page(const Wording::Words &words) const
{
	const System &system = before ? *before : *panel->selectedSystem;
	const string name = Around::NameOf(system, panel->player, words);
	if(panel->onlyShowSoldHere)
		return words(outfits ? "layer: outfits sold" : "layer: ships sold", {{"<system>", name}});
	if(panel->onlyShowStorageHere)
		return words(outfits ? "layer: outfits stored" : "layer: ships parked", {{"<system>", name}});
	return words(outfits ? "layer: map of outfits" : "layer: map of ships", {});
}



void Market::AddPlaces(Read &now, const string &legend, const Wording::Words &words) const
{
	AddRoute(now, words);
	vector<Read::Value> values;
	for(size_t i = 0; i < groups.size(); ++i)
	{
		// That it is for sale nowhere has to be known.
		if(i && groups[i].places.empty())
			continue;
		values.push_back({NAMES.at(i), false, Nearest(groups[i], words)});
		values.back().isOfRow = true;
		values.back().explanation = legend;
	}
	now.first = values.front().name;
	now.Insert(ranges::find_if_not(now.values, &Read::Value::isInRow), std::move(values));
	if(HasPlaces())
		now.uses = {words("layer: enter", {{"<use>", words("layer: plan nearest", {})}}), words("layer: into", {})};
}
