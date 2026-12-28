/* Wares.cpp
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

#include "Wares.h"

#include "Around.h"
#include "../CargoHold.h"
#include "../GameData.h"
#include "../Outfit.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../Ship.h"
#include "../StellarObject.h"
#include "../System.h"

#include <algorithm>
#include <memory>
#include <ranges>

using namespace std;

namespace {
	using Kind = Trail::Kind;
}



Wares::Wares(const PlayerInfo &player, const Article &article)
	: player(player), article(article)
{
}



string Wares::Name() const
{
	return article.outfit ? article.outfit->DisplayName() : article.ship ? article.ship->DisplayModelName() : string();
}



bool Wares::IsSold(const System &system) const
{
	return ranges::any_of(Shops(system), [this](const Planet *planet) { return Sells(*planet); });
}



bool Wares::IsKept(const System &system) const
{
	return ranges::any_of(Kept(), [&system](const auto &it) { return it.first.first == &system; });
}



vector<Trail::Group> Wares::Places() const
{
	const bool isOne = article.outfit || article.ship;
	Trail::Group sold = {isOne ? Kind::FOR_SALE : article.isShip ? Kind::SHIPYARDS : Kind::OUTFITTERS, {}};
	for(const System &system : GameData::Systems() | views::values)
		if(Around::IsOnMap(system) && IsSold(system))
		{
			const vector<const Planet *> shops = Shops(system);
			sold.places.push_back({&system, shops.size() == 1 ? shops.front() : nullptr});
		}
	Trail::Group mined = {Kind::MINED, {}};
	for(const auto &[system, outfit] : player.Harvested())
		if(outfit == article.outfit && Around::IsOnMap(*system))
			mined.places.push_back({system});
	Trail::Group kept = {article.isShip ? Kind::PARKED : Kind::STORED, {}};
	for(const auto &[system, planet] : Kept() | views::keys)
		kept.places.push_back({system, planet});
	return {sold, mined, kept};
}



string Wares::About(const Trail::Group &group, const Trail::Place &place, const Wording::Words &words) const
{
	const bool isKept = group.kind == Kind::STORED || group.kind == Kind::PARKED;
	const bool isSold = group.kind == Kind::FOR_SALE || group.kind == Kind::SHIPYARDS
		|| group.kind == Kind::OUTFITTERS;
	vector<const Planet *> planets = isSold ? Shops(*place.system) : vector<const Planet *>();
	if(isKept && place.planet)
		planets.push_back(place.planet);
	vector<string> told;
	for(const Planet *planet : planets)
	{
		const bool isOpen = !player.Flagship() || planet->CanLand(*player.Flagship());
		told.push_back(isOpen ? planet->DisplayName()
			: words("layer: refuses", {{"<planet>", planet->DisplayName()}}));
	}
	if(isKept)
		told.push_back(to_string(Kept().at({place.system, place.planet})));
	return Wording::Together(told);
}



bool Wares::Sells(const Planet &planet) const
{
	return article.isShip ? !article.ship || planet.Sells(article.ship)
		: !article.outfit || planet.Sells(article.outfit);
}



vector<const Planet *> Wares::Shops(const System &system) const
{
	vector<const Planet *> shops;
	if(!player.CanView(system) || !system.IsInhabited(player.Flagship()))
		return shops;
	for(const StellarObject &object : system.Objects())
	{
		const Planet *planet = object.HasSprite() && object.HasValidPlanet() ? object.GetPlanet() : nullptr;
		if(planet && (article.isShip ? planet->HasShipyard() : planet->HasOutfitter())
				&& ranges::find(shops, planet) == shops.end())
			shops.push_back(planet);
	}
	return shops;
}



map<pair<const System *, const Planet *>, int> Wares::Kept() const
{
	map<pair<const System *, const Planet *>, int> kept;
	if(article.isShip)
	{
		for(const shared_ptr<Ship> &ship : player.Ships())
			if(ship->IsParked() && ship->GetSystem()
					&& (!article.ship || GameData::Ships().Find(ship->TrueModelName()) == article.ship))
				++kept[{ship->GetSystem(), ship->GetPlanet()}];
		return kept;
	}
	// As the game does, for the planet can be gone with its plugin.
	for(const auto &[planet, storage] : player.PlanetaryStorage())
		for(const auto &[outfit, count] : storage.Outfits())
			if(count && planet->GetSystem() && planet->HasOutfitter() && (!article.outfit || outfit == article.outfit))
				kept[{planet->GetSystem(), planet}] += count;
	return kept;
}
