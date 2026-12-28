/* Around.cpp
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

#include "Around.h"

#include "../AI.h"
#include "../Command.h"
#include "../Engine.h"
#include "../Flotsam.h"
#include "../FormationPattern.h"
#include "../GameData.h"
#include "../Government.h"
#include "../Interface.h"
#include "../Minable.h"
#include "../orders/OrderSet.h"
#include "../Outfit.h"
#include "../Personality.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../Point.h"
#include "../Preferences.h"
#include "../Radar.h"
#include "../ship/ResourceLevels.h"
#include "../ScanType.h"
#include "../Screen.h"
#include "../Ship.h"
#include "../ShipJumpNavigation.h"
#include "../StellarObject.h"
#include "../System.h"
#include "../Wormhole.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

using namespace std;

namespace {
	// What a ship is doing on orders, in the order of the game.
	const array ORDERS = {"order: hold position", "order: hold position", "order: move", "order: follow", "order: gather",
		"order: attack", "order: attack", "order: hold fire", "order: mine", "order: pick up", "order: scan"};
	static_assert(ORDERS.size() == static_cast<size_t>(Orders::Types::TYPES_COUNT));

	// Whether some of it stands on the picture, with the ship in the middle.
	bool IsInSight(const Body &body, const Ship &flagship)
	{
		const Point place = body.Position() - flagship.Position();
		const Point half = Screen::Dimensions() / (2. * Preferences::ViewZoom());
		return abs(place.X()) - body.Radius() < half.X() && abs(place.Y()) - body.Radius() < half.Y();
	}

	// Its text consists of these parts. What the player has chosen says so.
	Thing Make(const Body &body, double radius, Thing::Kind kind, vector<string> parts, const PlayerInfo &player,
		const Wording::Words &words)
	{
		const vector<const void *> chosen = Around::Chosen(player);
		if(ranges::find(chosen, &body) != chosen.end())
			parts.push_back(words("layer: target", {}));
		if(Around::IsCommanded(body, player))
			parts.push_back(words("layer: chosen", {}));
		const Point place = body.Position() - player.Flagship()->Position();
		return {&body, kind, Wording::Together(parts), place.X(), place.Y(), radius};
	}

	// Where a wormhole leads, once the player has been through it.
	string Destination(const Planet &planet, const PlayerInfo &player, const Wording::Words &words)
	{
		const Wormhole &wormhole = *planet.GetWormhole();
		const System &system = wormhole.WormholeDestination(*player.GetSystem());
		if(!player.HasVisited(planet) || !wormhole.IsMappable() || !player.CanView(system))
			return {};
		return words("layer: leads to", {{"<system>", system.DisplayName()}});
	}

	// What the colour of a planet on the radar tells, and the barbs around it in space.
	string Standing(const StellarObject &object, const Ship &flagship, const Wording::Words &words)
	{
		const int color = object.RadarType(&flagship);
		return Wording::Together({object.GetPlanet()->CanLand(flagship) ? string() : words("layer: refused", {}),
			color == Radar::HOSTILE ? words("layer: hostile", {}) : string(),
			color == Radar::PLAYER ? words("layer: dominated", {}) : string()});
	}

	// The star and the planets. Only where the player can land there is a name.
	Thing Stellar(const StellarObject &object, const PlayerInfo &player, const Wording::Words &words)
	{
		const Ship &flagship = *player.Flagship();
		if(!object.HasValidPlanet() || !object.GetPlanet()->IsAccessible(&flagship))
			return Make(object, object.Radius(), Thing::Kind::BODY, {words(object.IsStar() ? "layer: star" : object.IsStation()
				? "layer: station" : object.IsMoon() ? "layer: moon" : "layer: planet", {})}, player, words);
		const Planet &planet = *object.GetPlanet();
		if(planet.IsWormhole())
			return Make(object, object.Radius(), Thing::Kind::EXIT, {planet.DisplayName(), planet.Noun(),
				Destination(planet, player, words)}, player, words);
		return Make(object, object.Radius(), Thing::Kind::PLANET, {planet.DisplayName(), planet.Noun(),
			Around::OwnerOf(planet, *player.GetSystem()), Standing(object, flagship, words)}, player, words);
	}

	bool IsThere(const Ship &ship, const PlayerInfo &player)
	{
		return &ship != player.Flagship() && ship.GetSystem() == player.GetSystem()
			&& (ship.IsTargetable() || ship.IsYours()) && !ship.IsDestroyed();
	}

	bool IsAttacker(const Ship &ship)
	{
		const shared_ptr<const Ship> target = ship.GetTargetShip();
		return Around::KindOf(ship) == Thing::Kind::ENEMY && target && target->IsYours();
	}

	// The name of the sentence that tells what keeps this ship of the fleet from a jump, and from the one that the player
	// has begun, as the colours of the fleet have it; or nothing. But a fighter that has a bay goes into it first.
	string_view Obstacle(const Ship &ship, const PlayerInfo &player)
	{
		const shared_ptr<const Ship> parent = ship.GetParent();
		if(ship.IsDisabled() || ship.IsHyperspacing() || (parent && parent->CanCarry(ship)))
			return {};
		if(!ship.JumpsRemaining())
			return "layer: cannot jump";
		const bool isJumping = player.Flagship()->Commands().Has(Command::JUMP);
		return !isJumping || ship.IsReadyToJump(true) ? "" : "layer: not ready";
	}

	// Who a ship is.
	vector<string> Names(const Ship &ship, const Wording::Words &words)
	{
		return {ship.GivenName(), ship.DisplayModelName(), ship.IsYours() ? string() : ship.GetGovernment()->DisplayName(),
			ship.GetPersonality().IsTarget() ? words("layer: wanted", {}) : string()};
	}

	void AddEffects(vector<string> &parts, const Ship &ship, const Wording::Words &words)
	{
		ranges::transform(Around::Effects(ship), back_inserter(parts), [&words](const string &effect) {
			return words(effect, {}); });
	}

	Thing Vessel(const Ship &ship, const PlayerInfo &player, const Wording::Words &words)
	{
		const Thing::Kind kind = Around::KindOf(ship);
		vector<string> parts = Names(ship, words);
		if(IsAttacker(ship))
			parts.push_back(words("layer: attacks", {}));
		// Of a wreck its kind says it. Fighters of somebody who flies along have no place in the list of the fleet.
		if(!ship.IsDisabled())
			AddEffects(parts, ship, words);
		else if(kind == Thing::Kind::OWN)
			parts.push_back(words("layer: disabled", {}));
		return Make(ship, ship.Radius(), kind, parts, player, words);
	}

	// What it does on orders of the player, and the formation in which it flies.
	void AddOrders(vector<string> &parts, const Ship &ship, const Engine &engine, const Wording::Words &words)
	{
		if(const OrderSet *orders = engine.GetAI().OrdersOf(ship))
			for(size_t i = 0; i < ORDERS.size(); ++i)
				if(orders->Has(static_cast<Orders::Types>(i)))
					parts.push_back(words(ORDERS.at(i), {}));
		if(const FormationPattern *formation = ship.GetFormationPattern())
			parts.push_back(words("layer: formation", {{"<name>", formation->TrueName()}}));
	}

	// What of its shields, its hull and its fuel is not full; the list of the fleet draws them for each ship.
	void AddBars(vector<string> &parts, const Ship &ship, const Wording::Words &words)
	{
		const auto Percent = [](double fraction) { return to_string(lround(100. * fraction)); };
		const auto Add = [&parts, &Percent](double most, double fraction, const string &text) {
			if(most > 0. && Percent(fraction) != Percent(1.))
				parts.push_back(text);
		};
		Add(ship.MaxShields(), ship.ShieldFraction(),
			words("display: shields", {{"<value>", Percent(ship.ShieldFraction())}}));
		Add(ship.MaxHull(), ship.HullFraction(), words("display: hull", {{"<value>", Percent(ship.HullFraction())}}));
		// One that is carried gives its fuel to its carrier, and gets some as it takes off.
		Add(ship.GetSystem() ? ship.MaxFuel() : 0., ship.FuelFraction(),
			words("display: fuel", {{"<value>", Percent(ship.FuelFraction())}}));
	}

	// A ship that flies along. One that is carried is where its carrier is.
	Thing Member(const Ship &ship, const Ship &carrier, const Engine &engine, const PlayerInfo &player,
		const Wording::Words &words)
	{
		const System &here = *player.GetSystem();
		const System &there = *carrier.GetSystem();
		vector<string> parts = Names(ship, words);
		if(&ship != &carrier)
			parts.push_back(words("layer: aboard", {{"<name>", Around::NameOf(carrier)}}));
		if(&there != &here)
			parts.push_back(words("layer: in system", {{"<system>", Around::NameOf(there, player, words)}}));
		if(ship.IsDisabled())
			parts.push_back(words("layer: disabled", {}));
		AddEffects(parts, ship, words);
		if(const string obstacle(&ship == &carrier ? Obstacle(ship, player) : string_view()); !obstacle.empty())
			parts.push_back(words(obstacle, {}));
		AddBars(parts, ship, words);
		// One that is carried keeps its orders until it takes off.
		if(&ship == &carrier)
			AddOrders(parts, ship, engine, words);

		Thing thing = Make(ship, carrier.Radius(), Thing::Kind::OWN, parts, player, words);
		thing.hasDistance = &there == &here;
		// It can go where the player does not know the way, and that is not told.
		const Point place = thing.hasDistance ? carrier.Position() - player.Flagship()->Position()
			: player.HasSeen(there) ? there.Position() - here.Position() : Point();
		thing.x = place.X();
		thing.y = place.Y();
		return thing;
	}

	void AddShips(vector<Thing> &things, const Engine &engine, const PlayerInfo &player, const Wording::Words &words)
	{
		for(const shared_ptr<Ship> &ship : engine.Ships())
			// One that has just gone into a bay the engine still has for a moment, but it is in no system any more.
			if(ship.get() != player.Flagship() && ship->GetSystem() && Around::IsListed(*ship))
				things.push_back(Member(*ship, *ship, engine, player, words));
			else if(IsThere(*ship, player))
				things.push_back(Vessel(*ship, player, words));
		for(const shared_ptr<Ship> &carrier : player.Ships())
			if(!carrier->IsDestroyed())
				for(const Ship::Bay &bay : carrier->Bays())
					if(bay.ship)
						things.push_back(Member(*bay.ship, *carrier, engine, player, words));
	}

	void AddExits(vector<Thing> &things, const PlayerInfo &player, const Wording::Words &words)
	{
		const Ship &flagship = *player.Flagship();
		const System &here = *player.GetSystem();
		const ShipJumpNavigation &navigation = flagship.JumpNavigation();
		for(const System *system : navigation.HasJumpDrive() ? here.JumpNeighbors(navigation.JumpRange()) : here.Links())
			if(player.HasSeen(*system))
			{
				const bool isNext = Around::Chosen(player)[Around::SYSTEM] == system;
				const string text = Wording::Together({Around::NameOf(*system, player, words),
					isNext ? words("layer: next jump", {}) : string()});
				const Point place = system->Position() - here.Position();
				things.push_back({system, Thing::Kind::EXIT, text, place.X(), place.Y(), 0., false});
			}
	}
}



vector<Thing> Around::Look(const Engine &engine, const PlayerInfo &player, const Wording::Words &words)
{
	const Ship &flagship = *player.Flagship();
	vector<Thing> things;
	for(const StellarObject &object : player.GetSystem()->Objects())
		if(object.HasSprite() && object.IsVisible(flagship.Position()))
			things.push_back(Stellar(object, player, words));
	AddExits(things, player, words);
	AddShips(things, engine, player, words);
	// What an asteroid is only the scanner tells, and of what drifts around only that with a picture of its own.
	for(const shared_ptr<Minable> &minable : engine.Minables())
	{
		const bool isScanned = player.CanScan(minable) & ScanType::ASTEROID;
		if(isScanned || IsInSight(*minable, flagship))
			things.push_back(Make(*minable, minable->Radius(), Thing::Kind::ASTEROID, {isScanned
				? minable->DisplayName() + ' ' + minable->Noun() : words("layer: asteroid", {})}, player, words));
	}
	for(const shared_ptr<Flotsam> &box : engine.Boxes())
		if(IsInSight(*box, flagship))
			things.push_back(Make(*box, box->Radius(), Thing::Kind::BOX, {box->OutfitType() && box->OutfitType()->FlotsamSprite()
				? box->OutfitType()->DisplayName() : words("layer: box", {})}, player, words));
	return things;
}



vector<const void *> Around::Chosen(const PlayerInfo &player)
{
	const Ship &flagship = *player.Flagship();
	const Body *ship = flagship.GetTargetShip().get();
	const Body *asteroid = flagship.GetTargetAsteroid().get();
	const Body *stellar = flagship.GetTargetStellar();
	// Without a route the key to jump chooses a system by itself.
	return {ship, asteroid, stellar, player.HasTravelPlan() ? player.TravelPlan().back() : flagship.GetTargetSystem()};
}



Around::Sight Around::SightOf(const Ship &target, const PlayerInfo &player)
{
	if(target.GetSystem() != player.GetSystem())
		return Sight::GONE;
	return target.IsTargetable() ? Sight::HERE : target.IsDestroyed() ? Sight::DESTROYED : Sight::GONE;
}



const string &Around::NameOf(const Ship &ship)
{
	return ship.GivenName().empty() ? ship.DisplayModelName() : ship.GivenName();
}



bool Around::IsOnMap(const System &system)
{
	return system.IsValid() && !system.Inaccessible();
}



string Around::NameOf(const System &system, const PlayerInfo &player, const Wording::Words &words)
{
	return player.KnowsName(system) ? system.DisplayName() : words("layer: unknown system", {});
}



string Around::Commanded(const PlayerInfo &player)
{
	vector<string> names;
	for(const weak_ptr<Ship> &escort : player.SelectedEscorts())
		if(const shared_ptr<const Ship> ship = escort.lock())
			names.push_back(NameOf(*ship));
	return Wording::Together(names);
}



Thing::Kind Around::KindOf(const Ship &ship)
{
	const Government &government = *ship.GetGovernment();
	const bool isAlong = government.IsPlayer() || ship.GetPersonality().IsEscort();
	if(ship.IsYours() || (isAlong && !government.IsEnemy()))
		return Thing::Kind::OWN;
	if(ship.IsDisabled())
		return Thing::Kind::WRECK;
	return government.IsEnemy() ? Thing::Kind::ENEMY : Thing::Kind::OTHER;
}



bool Around::IsListed(const Ship &ship)
{
	return KindOf(ship) == Thing::Kind::OWN && !ship.IsDestroyed() && (ship.IsYours() || !ship.CanBeCarried());
}



bool Around::IsCommanded(const Body &body, const PlayerInfo &player)
{
	return ranges::any_of(player.SelectedEscorts(), [&body](const weak_ptr<Ship> &ship) {
		const Body *chosen = ship.lock().get();
		return chosen == &body; });
}



string Around::OwnerOf(const Planet &planet, const System &system)
{
	const string &government = planet.GetGovernment()->DisplayName();
	return government == system.GetGovernment()->DisplayName() ? string() : government;
}



vector<Thing> Around::Attackers(const Engine &engine, const PlayerInfo &player, const Wording::Words &words)
{
	vector<Thing> things;
	for(const shared_ptr<Ship> &ship : engine.Ships())
		if(IsThere(*ship, player) && IsAttacker(*ship))
			things.push_back(Make(*ship, ship->Radius(), Thing::Kind::ENEMY, Names(*ship, words), player, words));
	ranges::sort(things, {}, [](const Thing &thing) { return hypot(thing.x, thing.y); });
	return things;
}



vector<string> Around::Wanted(const Engine &engine, const PlayerInfo &player)
{
	vector<string> names;
	for(const shared_ptr<Ship> &ship : engine.Ships())
		if(IsThere(*ship, player) && ship->GetPersonality().IsTarget())
			names.push_back(NameOf(*ship));
	return names;
}



vector<string> Around::Effects(const Ship &ship)
{
	const ResourceLevels now = ship.AvailableResources();
	const double shields = ship.MaxShields() > 0. ? 1. : 0.;
	const double tank = ship.MaxFuel() > 0. ? 1. : 0.;
	// As the game has it, what works on shields or fuel does nothing to a ship without them.
	const vector<pair<string, double>> levels = {{"layer: burning", now.burning}, {"layer: corroding", now.corrosion},
		{"layer: discharging", now.discharge * shields}, {"layer: disrupted", now.disruption * shields},
		{"layer: ionized", now.ionization}, {"layer: leaking", now.leakage * tank}, {"layer: scrambled", now.scrambling},
		{"layer: slowed", now.slowness}};
	const double least = GameData::Interfaces().Get("layer")->GetValue("least effect");
	vector<string> effects;
	if(ship.IsOverheated())
		effects.emplace_back("layer: overheated");
	for(const auto &[effect, level] : levels)
		if(level >= least)
			effects.push_back(effect);
	if(ship.NeedsEnergy())
		effects.emplace_back("layer: powerless");
	if(ship.IsCloaked())
		effects.emplace_back("layer: cloaked");
	return effects;
}



map<string, vector<string>> Around::Obstacles(const Engine &engine, const PlayerInfo &player)
{
	map<string, vector<string>> obstacles;
	if(!player.Flagship()->Commands().Has(Command::JUMP))
		return obstacles;
	for(const shared_ptr<Ship> &ship : engine.Ships())
		if(IsThere(*ship, player) && KindOf(*ship) == Thing::Kind::OWN)
			if(const string obstacle(Obstacle(*ship, player)); !obstacle.empty())
				obstacles[obstacle].push_back(NameOf(*ship));
	return obstacles;
}
