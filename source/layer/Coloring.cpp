/* Coloring.cpp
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

#include "Coloring.h"

#include "../Galaxy.h"
#include "../GameData.h"
#include "../Government.h"
#include "../Interface.h"
#include "../MapDetailPanel.h"
#include "../Mission.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../Ship.h"
#include "../image/Sprite.h"
#include "../StellarObject.h"
#include "../System.h"
#include "../Trade.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <limits>
#include <ranges>

using namespace std;

namespace {
	// The ways to colour the map but for the goods, each with the name of our word for it.
	const map<int, string> NAMES = {{MapPanel::SHOW_GOVERNMENT, "layer: government"},
		{MapPanel::SHOW_DANGER, "layer: danger"}, {MapPanel::SHOW_REPUTATION, "layer: reputation"},
		{MapPanel::SHOW_VISITED, "layer: visited"}, {MapPanel::SHOW_SHIPYARD, "layer: ships for sale"},
		{MapPanel::SHOW_OUTFITTER, "layer: outfits for sale"}, {MapPanel::SHOW_STARS, "layer: stars"}};
	// Those of the trading screen for a price, from low to high.
	const array LEVELS = {"layer: very low", "layer: low", "layer: medium", "layer: high", "layer: very high"};

	double Difference(const Color &one, const Color &other)
	{
		double sum = 0.;
		for(int i = 0; i <= 2; ++i)
			sum += abs(*next(one.Get(), i) - *next(other.Get(), i));
		return sum;
	}

	string Labelled(const string &name, const string &value, const Wording::Words &words)
	{
		return words("layer: value", {{"<name>", words(name, {})}, {"<value>", value}});
	}

	string Level(int price, const Trade::Commodity &good, const Wording::Words &words)
	{
		// A plugin can have a good with one price.
		const int range = good.high - good.low;
		const int level = max(0, price - good.low);
		return words(level >= range ? LEVELS.back()
			: LEVELS.at(LEVELS.size() * static_cast<size_t>(level) / static_cast<size_t>(range)), {});
	}

	// The last part of the name of a picture.
	string Bare(const Sprite &picture)
	{
		return picture.Name().substr(picture.Name().rfind('/') + 1);
	}

	// The word that stands over the stars there, if the map has it by now. Which systems belong to it only their data
	// tells, and that has some of them under another name.
	string Region(const System &system, const Wording::Words &words)
	{
		for(const Galaxy &galaxy : GameData::Galaxies() | views::values)
		{
			const Sprite *picture = galaxy.GetSprite();
			const string word = picture ? words("picture: " + picture->Name(), {}) : string();
			if(word.empty())
				continue;
			const string attribute = words("region: " + Bare(*picture), {});
			if(system.Attributes().contains(attribute.empty() ? Bare(*picture) : attribute))
				return word;
		}
		return {};
	}

	string Stars(const System &system)
	{
		vector<string> names;
		for(const Sprite *picture : system.GetMapIcons())
		{
			names.push_back(Bare(*picture));
			ranges::replace(names.back(), '-', ' ');
		}
		return Wording::Together(names);
	}
}



Coloring::Coloring(MapDetailPanel &map)
	: map(&map), legends(Legends())
{
	const int before = map.commodity;
	for(const auto &[mode, legend] : legends)
	{
		map.commodity = mode;
		map.UpdateCache();
		for(const auto &node : map.nodes)
			found[{mode, node.system}] = Nearest(legend, node.color);
	}
	map.commodity = before;
	map.UpdateCache();
}



vector<Coloring::Shade> Coloring::Of(const System &system, const Wording::Words &words) const
{
	const string &government = NAMES.at(MapPanel::SHOW_GOVERNMENT);
	const bool isKnown = map->player.CanView(system);
	vector<Shade> shades = {{government, isKnown ? system.GetGovernment()->DisplayName()
		: Labelled(government, words("layer: unexplored", {}), words)}};
	shades.push_back(Colored(MapPanel::SHOW_DANGER, system, words));
	shades.push_back(Colored(MapPanel::SHOW_REPUTATION, system, words));
	AddGoods(shades, system, words);
	shades.push_back(Colored(MapPanel::SHOW_VISITED, system, words));
	AddShops(shades, system, words);
	AddOwn(shades, system, words);
	if(const string region = Region(system, words); !region.empty())
		shades.push_back({"layer: region", Labelled("layer: region", region, words)});
	const string &stars = NAMES.at(MapPanel::SHOW_STARS);
	shades.push_back({stars, Labelled(stars, isKnown ? Stars(system) : words("layer: unexplored", {}), words)});
	return shades;
}



optional<double> Coloring::Height(const System &system, const string &name) const
{
	// Of thousands of systems the words would take a second.
	const vector<Shade> shades = Of(system, [](const string &, const auto &) { return string(); });
	const auto shade = ranges::find(shades, name, &Shade::name);
	return shade == shades.end() ? nullopt : shade->height;
}



string Coloring::Standing(const Government &government, const Wording::Words &words) const
{
	const double reputation = government.Reputation();
	const Legend &legend = legends.at(MapPanel::SHOW_REPUTATION);
	return words(legend[Nearest(legend, MapPanel::ReputationColor(reputation, reputation >= 0., false))].first, {});
}



string Coloring::Now() const
{
	return map->commodity >= 0 ? GameData::Commodities()[static_cast<size_t>(map->commodity)].name
		: NAMES.at(map->commodity);
}



void Coloring::Set(const string &name) const
{
	const vector<Trade::Commodity> &goods = GameData::Commodities();
	const auto good = ranges::find(goods, name, &Trade::Commodity::name);
	const auto it = ranges::find(NAMES, name, &pair<const int, string>::second);
	if(good != goods.end())
		map->SetCommodity(static_cast<int>(good - goods.begin()));
	// The stars have a map of their own.
	else if(it != NAMES.end() && it->first != MapPanel::SHOW_STARS)
		map->SetCommodity(it->first);
}



map<int, Coloring::Legend> Coloring::Legends()
{
	std::map<int, Legend> legends;
	Legend &danger = legends[MapPanel::SHOW_DANGER];
	danger = {{"layer: no danger", MapPanel::DangerColor(numeric_limits<double>::quiet_NaN())}};
	const array dangers = {"layer: minimal danger", "layer: low danger", "layer: moderate danger", "layer: high danger"};
	for(size_t i = 0; i < dangers.size(); ++i)
		danger.emplace_back(dangers.at(i), MapPanel::DangerColor(static_cast<double>(i)
			/ static_cast<double>(dangers.size() - 1)));

	Legend &reputation = legends[MapPanel::SHOW_REPUTATION];
	reputation = {{"layer: restricted", MapPanel::ReputationColor(0., false, false)}};
	const array hostile = {"layer: slightly hostile", "layer: hostile", "layer: very hostile"};
	const array friendly = {"layer: slightly friendly", "layer: friendly", "layer: very friendly"};
	const vector<double> &shown = GameData::Interfaces().Get("layer")->GetList("shades of reputation");
	for(size_t i = 0; i < hostile.size(); ++i)
	{
		reputation.emplace(reputation.begin(), hostile.at(i), MapPanel::ReputationColor(-shown[i], false, false));
		reputation.emplace_back(friendly.at(i), MapPanel::ReputationColor(shown[i], true, false));
	}
	reputation.emplace_back("layer: dominated", MapPanel::ReputationColor(0., false, true));

	legends[MapPanel::SHOW_VISITED] = {{"layer: none visited", MapPanel::MapColor(-1.)},
		{"layer: some visited", MapPanel::MapColor(0.)}, {"layer: all visited", MapPanel::MapColor(1.)}};
	for(Legend &legend : legends | views::values)
		legend.emplace(legend.begin(), "layer: uninhabited", MapPanel::UninhabitedColor());
	return legends;
}



size_t Coloring::Nearest(const Legend &legend, const Color &color)
{
	const auto nearest = ranges::min_element(legend, {}, [&color](const auto &it) {
		return Difference(it.second, color); });
	return static_cast<size_t>(nearest - legend.begin());
}



Coloring::Shade Coloring::Colored(int mode, const System &system, const Wording::Words &words) const
{
	const string &name = NAMES.at(mode);
	if(!map->player.CanView(system))
		return {name, Labelled(name, words("layer: unexplored", {}), words)};
	const auto it = found.find({mode, &system});
	// A mission can lead to a system that was closed since the player was there: the map draws it no more.
	if(it == found.end())
		return {name, {}};
	const size_t height = it->second;
	const string value = words(legends.at(mode)[height].first, {});
	// What the player is to somebody tells by itself what it is about.
	return {name, height && mode == MapPanel::SHOW_REPUTATION ? value : Labelled(name, value, words),
		height ? optional(static_cast<double>(height)) : nullopt};
}



void Coloring::AddGoods(vector<Shade> &shades, const System &system, const Wording::Words &words) const
{
	const Ship *flagship = map->player.Flagship();
	const bool isKnown = map->player.CanView(system);
	const bool hasMarket = isKnown && system.IsInhabited(flagship);
	const System &here = map->playerSystem;
	for(const Trade::Commodity &good : GameData::Commodities())
	{
		const int price = hasMarket ? system.Trade(good.name) : 0;
		const int local = &system != &here && here.IsInhabited(flagship) ? here.Trade(good.name) : 0;
		// As the map writes it.
		const string number = to_string(price - local);
		const string difference = price > local ? words("layer: more", {{"<number>", number}}) : number;
		if(price)
			shades.push_back({good.name, words("layer: price", {{"<name>", good.name}, {"<value>",
				Wording::Together({to_string(price), Level(price, good, words), local ? difference : string()})}}), price});
		else
			shades.push_back({good.name, Wording::Together({good.name,
				words(isKnown ? "layer: not for sale" : "layer: unexplored", {})})});
	}
}



void Coloring::AddShops(vector<Shade> &shades, const System &system, const Wording::Words &words) const
{
	size_t ships = 0;
	size_t outfits = 0;
	const bool isKnown = map->player.CanView(system);
	if(isKnown && system.IsInhabited(map->player.Flagship()))
		for(const StellarObject &object : system.Objects())
			if(object.HasSprite() && object.HasValidPlanet())
			{
				ships += object.GetPlanet()->ShipyardStock().size();
				outfits += object.GetPlanet()->OutfitterStock().size();
			}
	for(const auto &[mode, count] : {pair(MapPanel::SHOW_SHIPYARD, ships), pair(MapPanel::SHOW_OUTFITTER, outfits)})
		shades.push_back({NAMES.at(mode), Labelled(NAMES.at(mode), isKnown ? to_string(count)
			: words("layer: unexplored", {}), words), count ? optional(static_cast<double>(count)) : nullopt});
}



void Coloring::AddOwn(vector<Shade> &shades, const System &system, const Wording::Words &words) const
{
	const auto Counted = [&shades, &words](const string &name, size_t count, const string &more) {
		if(count)
			shades.push_back({name, Wording::Together({Labelled(name, to_string(count), words), more}),
				static_cast<double>(count)});
	};
	const auto jobs = ranges::count_if(map->player.AvailableJobs(), [&system](const Mission &job) {
		return job.Destination()->IsInSystem(&system); });
	Counted("layer: jobs here", static_cast<size_t>(jobs), {});
	if(map->player.HasEscortDestination() && map->player.GetEscortDestination().first == &system)
		shades.push_back({"layer: fleet sent", words("layer: fleet sent", {})});
	const auto own = map->escortSystems.find(&system);
	if(own == map->escortSystems.end())
		return;
	const auto &[active, parked, stored] = own->second;
	// The map does not count the ship that the player flies.
	const bool hasFlagship = active && &system == &map->playerSystem && map->player.Flagship();
	Counted("layer: ships there", active - (hasFlagship ? 1 : 0), {});
	Counted("layer: parked there", parked, {});
	size_t outfits = 0;
	vector<string> places;
	for(const auto &[planet, count] : stored)
	{
		outfits += count;
		places.push_back(planet->DisplayName());
	}
	Counted("layer: stored there", outfits, Wording::Together(places));
}
