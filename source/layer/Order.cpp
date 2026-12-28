/* Order.cpp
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

#include "Order.h"

#include "../AI.h"
#include "Around.h"
#include "../CargoHold.h"
#include "../Command.h"
#include "../Engine.h"
#include "../Flotsam.h"
#include "../Hardpoint.h"
#include "../Minable.h"
#include "../PlayerInfo.h"
#include "../Preferences.h"
#include "../ScanType.h"
#include "../Ship.h"
#include "../StellarObject.h"
#include "../System.h"
#include "../Weapon.h"

#include <algorithm>
#include <list>
#include <memory>
#include <vector>

using namespace std;

namespace {
	// The orders of the game are for the ships that are selected. For as long as this lives that is the flagship alone.
	class Alone {
	public:
		explicit Alone(PlayerInfo &player);
		Alone(const Alone &) = delete;
		Alone(Alone &&) = delete;
		Alone &operator=(const Alone &) = delete;
		Alone &operator=(Alone &&) = delete;
		~Alone();

	private:
		PlayerInfo &player;
		vector<weak_ptr<Ship>> selected;
	};

	Alone::Alone(PlayerInfo &player)
		: player(player), selected(player.SelectedEscorts())
	{
		player.SelectEscort(player.Flagship(), false);
	}

	Alone::~Alone()
	{
		player.ClearSelectedEscorts();
		for(const weak_ptr<Ship> &ship : selected)
			player.SelectEscort(ship.lock().get(), true);
	}

	template<class Type>
	shared_ptr<Type> Find(const list<shared_ptr<Type>> &all, const Thing &thing)
	{
		return *ranges::find_if(all, [&thing](const shared_ptr<Type> &it) {
			const Body *body = it.get();
			return body == thing.id; });
	}

	// One of the player that this is, also if it is carried; or nothing.
	shared_ptr<Ship> FindOwn(const PlayerInfo &player, const Thing &thing)
	{
		const auto it = ranges::find_if(player.Ships(), [&thing](const shared_ptr<Ship> &ship) {
			const Body *body = ship.get();
			return body == thing.id; });
		return it == player.Ships().end() ? nullptr : *it;
	}

	const StellarObject &FindStellar(const System &system, const Thing &thing)
	{
		return *ranges::find_if(system.Objects(), [&thing](const StellarObject &object) {
			const Body *body = &object;
			return body == thing.id; });
	}

	// What the ship did by itself until now is over, and that needs no word where something else takes its place.
	void Steer(const Command &command, Engine &engine)
	{
		engine.DisengageAutopilot();
		engine.GiveCommand(command);
	}

	// The next jump goes there. If that is another way than she had planned, her route is gone; that a single jump is
	// says nothing new.
	string Jump(const System &system, Engine &engine, PlayerInfo &player, const Wording::Words &words)
	{
		Ship &flagship = *player.Flagship();
		const System *target = flagship.GetTargetSystem();
		flagship.SetTargetSystem(&system);
		if(!flagship.JumpsRemaining(false))
		{
			flagship.SetTargetSystem(target);
			return words("layer: no jump", {});
		}
		Steer(Command::JUMP, engine);
		vector<const System *> &plan = player.TravelPlan();
		if(!plan.empty() && plan.back() == &system)
			return {};
		if(plan.size() > 1 || (!plan.empty() && player.TravelDestination()))
			player.DropTravelPlan();
		plan = {&system};
		player.SetTravelDestination(nullptr);
		return {};
	}

	// By itself a ship fires at an asteroid only what takes no ammunition, and not all of that does it harm.
	bool CanMine(const Weapon &weapon)
	{
		return !weapon.Icon() && !weapon.Ammo() && weapon.MinableDamage() + weapon.RelativeMinableDamage() > 0.;
	}

	bool HasGun(const Ship &ship, Thing::Kind target)
	{
		return ranges::any_of(ship.Weapons(), [target](const Hardpoint &hardpoint) {
			return hardpoint.GetOutfit() && !hardpoint.IsSpecial()
				&& (target != Thing::Kind::ASTEROID || CanMine(*hardpoint.GetWeapon())); });
	}

	string Needs(const string &setting, const Wording::Words &words)
	{
		return words("layer: needs setting", {{"<setting>", Preferences::DisplayName(setting)}});
	}

	// Whether the ship can do what only an order brings about, or else why not.
	string Refusal(const Thing &thing, const Engine &engine, const PlayerInfo &player, const Wording::Words &words)
	{
		const Ship &flagship = *player.Flagship();
		const bool isToShoot = thing.kind == Thing::Kind::ENEMY || thing.kind == Thing::Kind::ASTEROID;
		if(!Preferences::Has(Preferences::CONTROL_FLAGSHIP_WITH_ORDERS))
			return Needs(Preferences::CONTROL_FLAGSHIP_WITH_ORDERS, words);
		if(thing.kind == Thing::Kind::ASTEROID && !player.HasScanner(ScanType::ASTEROID))
			return words("layer: no scanner", {});
		if(isToShoot && !HasGun(flagship, thing.kind))
			return words("layer: no weapon", {});
		if(isToShoot && Preferences::GetAutoFire() == Preferences::AutoFire::OFF)
			return Needs(Preferences::AUTO_FIRE, words);
		if(thing.kind != Thing::Kind::BOX)
			return {};
		const Flotsam &box = *Find(engine.Boxes(), thing);
		return flagship.Cargo().Free() < box.UnitSize() ? words("layer: no room", {})
			: flagship.CanPickUp(box) ? string() : words("layer: not that one", {});
	}

	// What the game has no command for goes by an order.
	string Send(const Thing &thing, Engine &engine, PlayerInfo &player, const Wording::Words &words)
	{
		string refusal = Refusal(thing, engine, player, words);
		if(!refusal.empty())
			return refusal;

		// Of the same order a second time the game would make none.
		engine.DisengageAutopilot();
		Ship &flagship = *player.Flagship();
		AI &ai = engine.GetAI();
		const Alone alone(player);
		if(thing.kind == Thing::Kind::ENEMY)
		{
			const shared_ptr<Ship> enemy = Find(engine.Ships(), thing);
			flagship.SetTargetShip(enemy);
			ai.IssueShipTarget(enemy);
		}
		else if(thing.kind == Thing::Kind::BOX)
		{
			flagship.SetTargetFlotsam(Find(engine.Boxes(), thing));
			ai.IssueHarvest();
		}
		else if(thing.kind == Thing::Kind::ASTEROID)
		{
			const shared_ptr<Minable> asteroid = Find(engine.Minables(), thing);
			// Out of range of the scanner nobody knows what it is, so then the game chooses it on the way.
			flagship.SetTargetAsteroid(player.CanScan(asteroid) & ScanType::ASTEROID ? asteroid : nullptr);
			ai.IssueAsteroidTarget(asteroid);
			// It breaks all the same, and others may pick up what comes out.
			if(!flagship.Cargo().Free())
				return words("layer: no room", {});
		}
		else
			ai.IssueMoveTarget(FindStellar(*player.GetSystem(), thing).Position(), player.GetSystem());
		return {};
	}

	// The ships that get the orders go there and do what fits, by the orders that the right button of the mouse gives.
	string SendFleet(const Thing &thing, Engine &engine, const PlayerInfo &player, const Wording::Words &words)
	{
		if(thing.kind == Thing::Kind::ASTEROID && !player.HasScanner(ScanType::ASTEROID))
			return words("layer: no scanner", {});
		AI &ai = engine.GetAI();
		if(thing.kind == Thing::Kind::BOX)
			ai.IssueHarvest();
		else if(thing.kind == Thing::Kind::ASTEROID)
			ai.IssueAsteroidTarget(Find(engine.Minables(), thing));
		else if(thing.kind == Thing::Kind::EXIT && !thing.hasDistance)
		{
			// As on the map, not to where she has never been.
			const System &system = *static_cast<const System *>(thing.id);
			if(player.CanView(system))
				ai.IssueMoveTarget(Point(), &system);
		}
		else if(thing.kind == Thing::Kind::EXIT || thing.kind == Thing::Kind::PLANET || thing.kind == Thing::Kind::BODY)
			ai.IssueMoveTarget(FindStellar(*player.GetSystem(), thing).Position(), player.GetSystem());
		else
			ai.IssueShipTarget(Find(engine.Ships(), thing));
		return {};
	}

	// From now on only this ship gets the orders to the fleet, and if it was the only one the whole fleet does. With Shift
	// it comes to those that get them, or goes. The target stays what it is, for that is whom they are to fight.
	void Choose(const Ship &ship, bool hasShift, PlayerInfo &player)
	{
		if(Around::IsCommanded(ship, player) && (hasShift || player.SelectedEscorts().size() == 1))
		{
			player.DeselectEscort(&ship);
			return;
		}
		if(!hasShift)
			player.ClearSelectedEscorts();
		player.SelectEscort(&ship, true);
	}

	// A ship that is disabled is boarded, and a friend is hailed.
	void Meet(const Thing &thing, Engine &engine, PlayerInfo &player, Command &show)
	{
		const shared_ptr<Ship> ship = Find(engine.Ships(), thing);
		player.Flagship()->SetTargetShip(ship);
		if(ship->IsDisabled())
		{
			Steer(Command::BOARD, engine);
			return;
		}
		show = Command::HAIL;
	}
}



string Order::Give(const Thing &thing, bool hasShift, Engine &engine, PlayerInfo &player, Command &show,
	const Wording::Words &words)
{
	const shared_ptr<const Ship> own = FindOwn(player, thing);
	// One that lies here disabled is boarded, as any other.
	const bool isToBoard = own && own->IsDisabled() && own->GetSystem() == player.GetSystem();
	// Of somebody else who flies along and is in another system nothing can be asked.
	const bool isAway = thing.kind == Thing::Kind::OWN && !thing.hasDistance;
	if(hasShift || isAway || (own && !isToBoard))
	{
		if(own)
			Choose(*own, hasShift, player);
		return own || isAway ? string() : SendFleet(thing, engine, player, words);
	}
	switch(thing.kind)
	{
	case Thing::Kind::OTHER:
	case Thing::Kind::WRECK:
	case Thing::Kind::OWN:
		Meet(thing, engine, player, show);
		return {};
	case Thing::Kind::EXIT:
		if(!thing.hasDistance)
			return Jump(*static_cast<const System *>(thing.id), engine, player, words);
		[[fallthrough]];
	case Thing::Kind::PLANET:
		player.Flagship()->SetTargetStellar(&FindStellar(*player.GetSystem(), thing));
		Steer(Command::LAND, engine);
		return {};
	default:
		return Send(thing, engine, player, words);
	}
}
