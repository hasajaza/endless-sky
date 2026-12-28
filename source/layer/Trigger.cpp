/* Trigger.cpp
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

#include "Trigger.h"

#include "Around.h"
#include "../Command.h"
#include "../Engine.h"
#include "../Hardpoint.h"
#include "../Minable.h"
#include "../PlayerInfo.h"
#include "../Point.h"
#include "../Ship.h"
#include "../Weapon.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

using namespace std;

namespace {
	using Guns = vector<const Hardpoint *>;

	// That nothing reaches the target, and why.
	string Gone(const Ship &target, const PlayerInfo &player, const Wording::Words &words)
	{
		const Around::Sight sight = Around::SightOf(target, player);
		if(sight == Around::Sight::HERE)
			return {};
		return sight == Around::Sight::DESTROYED ? words("layer: ship destroyed", {{"<name>", Around::NameOf(target)}})
			: Wording::Together({Around::NameOf(target), words("layer: out of sight", {})});
	}

	string Unscanned(const PlayerInfo &player, const Wording::Words &words)
	{
		const Ship &flagship = *player.Flagship();
		const double cargo = flagship.CargoScanPower();
		const double outfits = flagship.OutfitScanPower();
		if(cargo + outfits <= 0.)
			return words("layer: no ship scanner", {});
		const shared_ptr<const Ship> target = flagship.GetTargetShip();
		if(!target)
			return words("layer: no target", {});
		string gone = Gone(*target, player, words);
		if(!gone.empty())
			return gone;

		// What another ship of the fleet has scanned is known as well.
		const double most = max(player.CargoScanFraction(target) < 1. ? cargo : 0.,
			player.OutfitScanFraction(target) < 1. ? outfits : 0.);
		if(most <= 0. || flagship.CannotAct(Ship::ActionType::SCAN))
			return words("layer: nothing", {});
		// This is how the game makes a range of it.
		return flagship.Position().Distance(target->Position()) > 100. * sqrt(most) ? words("layer: too far", {}) : string();
	}

	Guns Of(const Ship &ship, bool isPrimary)
	{
		Guns guns;
		for(const Hardpoint &gun : ship.Weapons())
			if(gun.GetOutfit() && !gun.IsSpecial() && isPrimary == !gun.GetWeapon()->Icon())
				guns.push_back(&gun);
		return guns;
	}

	// Why none of these can fire.
	string Empty(const Guns &guns, const Ship &flagship, const Wording::Words &words)
	{
		const auto Lacks = [&guns, &flagship](Ship::CanFireResult what) {
			return ranges::any_of(guns, [&flagship, what](const Hardpoint *gun) {
				return flagship.CanFire(gun->GetWeapon()) == what; });
		};
		// The game counts fuel as the ammunition of what fires with that.
		if(Lacks(Ship::CanFireResult::NO_AMMO) || Lacks(Ship::CanFireResult::NO_FUEL))
			return words("layer: no ammunition", {});
		return words(Lacks(Ship::CanFireResult::NO_RESOURCES) ? "layer: no energy" : "layer: nothing", {});
	}

	// Whether what this fires gets as far as where the target is by then. The speed of the ship is lost on what drives
	// itself.
	bool Reaches(const Weapon &weapon, const Body &target, const Ship &flagship)
	{
		const bool isDriven = weapon.Homing() || weapon.Acceleration() > 0.;
		const Point speed = target.Velocity() - (isDriven ? Point() : flagship.Velocity());
		const Point place = target.Position() - flagship.Position() + weapon.TotalLifetime() * speed;
		return place.Length() <= weapon.Range() + target.Radius();
	}

	// Why what these fire hits nothing. Where the ship points is not looked at: on orders it aims by itself.
	string Short(const Guns &guns, const PlayerInfo &player, const Wording::Words &words)
	{
		const Ship &flagship = *player.Flagship();
		const shared_ptr<const Ship> ship = flagship.GetTargetShip();
		const shared_ptr<const Minable> asteroid = flagship.GetTargetAsteroid();
		string gone = ship ? Gone(*ship, player, words) : string();
		if(!gone.empty())
			return gone;
		const Body *target = ship ? static_cast<const Body *>(ship.get()) : asteroid.get();
		// A missile flies on straight ahead without one.
		if(!target)
			return ranges::all_of(guns, &Hardpoint::IsHoming) ? words("layer: no target", {}) : string();
		const bool isInRange = ranges::any_of(guns, [&flagship, target](const Hardpoint *gun) {
			return Reaches(*gun->GetWeapon(), *target, flagship); });
		return isInRange ? string() : words("layer: too far", {});
	}

	string Unfired(const PlayerInfo &player, bool isPrimary, const Wording::Words &words)
	{
		const Ship &flagship = *player.Flagship();
		Guns guns = Of(flagship, isPrimary);
		if(guns.empty())
			return words("layer: no weapon", {});
		if(!isPrimary)
			erase_if(guns, [&player](const Hardpoint *gun) {
				return !player.SelectedSecondaryWeapons().contains(gun->GetOutfit()); });
		if(guns.empty())
			return words("layer: no weapon chosen", {});
		if(flagship.CannotAct(Ship::ActionType::FIRE))
			return words("layer: nothing", {});
		Guns able;
		ranges::copy_if(guns, back_inserter(able), [&flagship](const Hardpoint *gun) {
			return !gun->IsBlind() && flagship.CanFire(gun->GetWeapon()) == Ship::CanFireResult::CAN_FIRE; });
		if(able.empty())
			return Empty(guns, flagship, words);
		string refusal = Short(able, player, words);
		// A launcher can take seconds. The main guns load in a moment, while their key is held.
		const bool isLoading = !isPrimary && ranges::none_of(able, &Hardpoint::IsReady);
		return refusal.empty() && isLoading ? words("layer: loading", {}) : refusal;
	}
}



bool Trigger::IsOne(const Command &command)
{
	return command.Has(Command::PRIMARY | Command::SECONDARY | Command::SCAN);
}



string Trigger::Refusal(const Command &command, const Engine &engine, const PlayerInfo &player,
	const Wording::Words &words)
{
	const string refusal = command.Has(Command::SCAN) ? Unscanned(player, words)
		: Unfired(player, command.Has(Command::PRIMARY), words);
	// Nor in a pause, for the ship does it only as long as the key is held.
	return refusal.empty() && engine.IsPaused() ? words("layer: nothing", {}) : refusal;
}
