/* Signs.cpp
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

#include "Signs.h"

#include "../AI.h"
#include "../AlertLabel.h"
#include "Around.h"
#include "../Command.h"
#include "../Engine.h"
#include "../GameData.h"
#include "../Government.h"
#include "../Interface.h"
#include "Lookout.h"
#include "../orders/OrderSet.h"
#include "../PlayerInfo.h"
#include "../Point.h"
#include "../Projectile.h"
#include "../Ship.h"
#include "../ShipEvent.h"
#include "../ShipJumpNavigation.h"
#include "Thing.h"
#include "../Weapon.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <string>
#include <string_view>

using namespace std;

namespace {
	using List = vector<Alarm::Sign>;

	// A gauge of the ship is hit, and how low it is: each of these percentages is a sign of its own.
	void AddGauge(List &signs, const string &name, const map<string, string> &places, long percent, bool isHit,
		const Wording::Words &words)
	{
		const string gauge = words(name, places);
		const string text = isHit ? words("layer: hit", {{"<gauge>", gauge}}) : gauge;
		if(isHit)
			signs.push_back({name, nullptr, text});
		for(const double level : GameData::Interfaces().Get("layer")->GetList("low gauges"))
			if(static_cast<double>(percent) < level)
				signs.push_back({name + to_string(level), nullptr, text});
	}

	// The ship is in this state, by the name of its sentence, or no longer.
	Alarm::Sign State(const string &name, const Wording::Words &words)
	{
		const string state = words(name, {});
		return {name, nullptr, words("layer: is", {{"<state>", state}}),
			words("layer: is no longer", {{"<state>", state}})};
	}

	// How the ship of the player is.
	void AddShip(List &signs, const Ship &ship, const Wording::Words &words)
	{
		const bool isHit = ship.DamageOverlayTimer();
		const long shields = ship.MaxShields() > 0. ? lround(100. * ship.ShieldFraction()) : 0;
		const long hull = lround(100. * ship.HullFraction());
		if(ship.MaxShields() > 0.)
			AddGauge(signs, "display: shields", {{"<value>", to_string(shields)}}, shields, isHit && shields, words);
		AddGauge(signs, "display: hull", {{"<value>", to_string(hull)}}, hull, isHit && !shields, words);

		if(ship.IsDisabled())
			signs.push_back(State("layer: disabled", words));
		for(const string &effect : Around::Effects(ship))
		{
			Alarm::Sign sign = State(effect, words);
			// Of these two the end is news as well, for then it can fly again or is seen again.
			const bool isHot = effect == "layer: overheated";
			if(!isHot && effect != "layer: cloaked")
				sign.over.reset();
			// That this begins the game says itself.
			if(isHot)
				sign.text.clear();
			signs.push_back(sign);
		}
	}

	// The ship has just come to a standstill, by the autopilot or where it was sent. A ship that holds its position
	// does that after every push as well, and that is no news.
	void AddStop(List &signs, const AI &ai, const Ship &ship, const Wording::Words &words)
	{
		const OrderSet *orders = ai.OrdersOf(ship);
		const bool isSent = orders && orders->Has(Orders::Types::MOVE_TO);
		// In one frame it still brakes and lies still already.
		const bool isStill = ship.Commands().Has(Command::STOP) && ship.Velocity().Length() <= Ship::VELOCITY_ZERO;
		// As something that can be over it is news each time.
		if(isStill && (isSent || ai.Autopilot().Has(Command::STOP)))
			signs.push_back({"layer: stopped", nullptr, words("layer: stopped", {}), string()});
	}

	// Which kind of missile this is to the player, or nothing.
	string_view KindOf(const Projectile &shot, const Ship &flagship)
	{
		if(shot.IsDead() || !shot.GetGovernment() || !shot.GetGovernment()->IsEnemy())
			return {};
		if(shot.GetWeapon().TriggersNukeAlert())
			return "layer: nuclear missiles";
		if(!shot.MissileStrength() || shot.Target() != &flagship)
			return {};
		return AlertLabel::IsDangerous(shot, flagship) ? "layer: dangerous missiles" : "layer: missiles";
	}

	void AddAttacks(List &signs, const Engine &engine, const PlayerInfo &player, const Wording::Words &words)
	{
		const vector<Thing> attackers = Around::Attackers(engine, player, words);
		for(const Thing &ship : attackers)
			signs.push_back({"layer: attacks", ship.id, Lookout::Text(ship, words), {}, true});

		const Ship &flagship = *player.Flagship();
		map<string, vector<const Projectile *>> missiles;
		for(const Projectile &shot : engine.Projectiles())
			if(const string kind(KindOf(shot, flagship)); !kind.empty())
				missiles[kind].push_back(&shot);
		for(const auto &[kind, shots] : missiles)
		{
			const Projectile *nearest = *ranges::min_element(shots, {}, [&flagship](const Projectile *shot) {
				return shot->Position().Distance(flagship.Position());
			});
			const Point place = nearest->Position() - flagship.Position();
			const string text = Wording::Together({words(kind, {}), to_string(shots.size())});
			Alarm::Sign sign = {kind, nullptr,
				Lookout::Text({nearest, Thing::Kind::BODY, text, place.X(), place.Y()}, words)};
			// The siren for a nuclear missile goes on as well.
			sign.isUrgent = kind != "layer: missiles";
			signs.push_back(sign);
		}
	}

	// What becomes of the other ships that matter to the player: those that fly with it, those that it fights, and the
	// target.
	void AddFates(List &signs, Engine &engine, const Ship &flagship, const Wording::Words &words)
	{
		const shared_ptr<const Ship> target = flagship.GetTargetShip();
		for(const ShipEvent &event : engine.Events())
		{
			const shared_ptr<const Ship> ship = event.Target();
			const Government *actor = event.ActorGovernment();
			if(!ship || ship.get() == &flagship)
				continue;
			if(Around::KindOf(*ship) != Thing::Kind::OWN && ship != target && !(actor && actor->IsPlayer()))
				continue;
			const string name = Around::NameOf(*ship);
			// That a ship of the fleet is destroyed the game says itself.
			if((event.Type() & ShipEvent::DESTROY) && !ship->IsYours())
				signs.push_back({"layer: ship destroyed", ship.get(), words("layer: ship destroyed", {{"<name>", name}})});
			else if((event.Type() & ShipEvent::DISABLE) && !(event.Type() & ShipEvent::DESTROY))
				signs.push_back({"layer: ship disabled", ship.get(), words(ship->IsYours() ? "layer: own disabled"
					: "layer: ship disabled", {{"<name>", name}})});
		}
		if(!target || target->IsYours())
			return;
		// One that is cloaked, lands or has just jumped goes from the picture, and the display still names it. That the
		// player leaves it behind is no news.
		const bool isHere = target->GetSystem() == flagship.GetSystem();
		if(target->IsCloaked() || (isHere ? target->IsLanding() : target->IsHyperspacing()))
			signs.push_back({"layer: out of sight", target.get(), Wording::Together({Around::NameOf(*target),
				words("layer: out of sight", {})})});
	}

	void AddJump(List &signs, const Engine &engine, const PlayerInfo &player, const Wording::Words &words)
	{
		const Ship &flagship = *player.Flagship();
		if(flagship.IsEnteringHyperspace())
			signs.push_back({"layer: hyperspace", player.GetSystem(), words("layer: hyperspace", {})});
		// The jump itself takes the fuel bit by bit, so before the end of it that would sound as if it failed. Along a route
		// the game says it, as soon as the ship tries.
		const double needed = flagship.JumpNavigation().JumpFuel(flagship.GetTargetSystem());
		if(!player.HasTravelPlan() && !flagship.IsHyperspacing() && flagship.FuelLevel() < needed)
			signs.push_back({"layer: no fuel", nullptr, words("layer: no fuel", {})});
		// The others are not ready as long as they turn, and that only matters once her ship waits for it.
		const bool isWaiting = flagship.Commands().Has(Command::WAIT) && flagship.IsReadyToJump(true);
		for(const auto &[obstacle, names] : Around::Obstacles(engine, player))
		{
			const string text = words("layer: kept", {{"<why>", words(obstacle, {})}, {"<names>", Wording::Together(names)}});
			// Those get ready one by one, which is no news; but another one that cannot jump is.
			if(obstacle != "layer: not ready")
				signs.push_back({text, nullptr, text});
			else if(isWaiting)
				signs.push_back({obstacle, nullptr, text});
		}
	}
}



vector<Alarm::Sign> Signs::Look(Engine &engine, const PlayerInfo &player, const Wording::Words &words)
{
	const Ship &flagship = *player.Flagship();
	List signs;
	AddShip(signs, flagship, words);
	AddStop(signs, engine.GetAI(), flagship, words);
	AddAttacks(signs, engine, player, words);
	AddFates(signs, engine, flagship, words);
	AddJump(signs, engine, player, words);
	return signs;
}
