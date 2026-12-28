/* Gauges.cpp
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

#include "Gauges.h"

#include "../AmmoDisplay.h"
#include "Around.h"
#include "../CargoHold.h"
#include "../text/Format.h"
#include "../GameData.h"
#include "../Hardpoint.h"
#include "../Information.h"
#include "Lookout.h"
#include "../Minable.h"
#include "../Outfit.h"
#include "../PlayerInfo.h"
#include "../Point.h"
#include "../ScanType.h"
#include "../Ship.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <ranges>
#include <utility>

using namespace std;

namespace {
	using Values = vector<Read::Value>;

	string Percent(double fraction)
	{
		return to_string(lround(100. * fraction));
	}

	// A text of the display, by the name that it has there, behind the first word of ours.
	string Shown(const Information &display, const string &name)
	{
		return Wording::Bare(display.GetString(name.substr(name.find(' ') + 1)));
	}

	void Add(Values &values, const string &name, const string &text, const string &explanation)
	{
		Read::Value value = {name, false, text};
		value.isUnder = true;
		value.explanation = explanation;
		values.push_back(std::move(value));
	}

	// The value in words of ours, and what else there is to say of it. The game explains it under a name of its own.
	void Add(Values &values, const string &name, const map<string, string> &places, const Wording::Words &words,
		const string &more = {})
	{
		// What the display leaves empty is not there.
		if(ranges::any_of(places | views::values, &string::empty))
			return;
		const string text = Wording::Together({words(name, places), more});
		// A label goes on in the next text: "Hyperspace:".
		if(!values.empty() && values.back().text.ends_with(':'))
			values.back().text = Wording::Together({values.back().text, text});
		else
			Add(values, name, text, GameData::Tooltip(words("tip: " + name, {})));
	}

	// What is seen of a ship itself.
	string StateOf(const Ship &ship, const Wording::Words &words)
	{
		vector<string> states = {ship.IsDisabled() ? words("layer: disabled", {}) : string()};
		for(const string &effect : Around::Effects(ship))
			states.push_back(words(effect, {}));
		return Wording::Together(states);
	}

	// The ship that the display tells of, or nothing. One of the fleet it draws wherever that is.
	shared_ptr<const Ship> TargetOf(const PlayerInfo &player)
	{
		shared_ptr<const Ship> target = player.Flagship()->GetTargetShip();
		return target && (Around::IsListed(*target) || Around::SightOf(*target, player) == Around::Sight::HERE)
			? target : nullptr;
	}

	// How far a scan has come is a ring around the target, and it has another colour while that is too far away.
	string Begun(double scan)
	{
		return scan > 0. ? Percent(scan) : string();
	}

	string Reach(bool isInRange, const Wording::Words &words)
	{
		return isInRange ? string() : words("layer: out of range", {});
	}

	// Of a ship that has none the shields would sound as if they were shot down.
	void AddShip(Values &values, const Ship &ship, const Wording::Words &words)
	{
		if(ship.MaxShields() > 0.)
			Add(values, "display: shields", {{"<value>", Percent(ship.ShieldFraction())}}, words);
		Add(values, "display: hull", {{"<value>", Percent(ship.HullFraction())}}, words, StateOf(ship, words));
		Add(values, "display: energy", {{"<value>", Percent(ship.EnergyFraction())}}, words);
		Add(values, "display: heat", {{"<value>", Percent(ship.HeatFraction())}}, words);
		Add(values, "display: fuel", {{"<value>", Percent(ship.FuelFraction())}}, words,
			words("layer: jumps", {{"<number>", to_string(ship.JumpsRemaining())}}));
	}

	void AddTarget(Values &values, const PlayerInfo &player, const Wording::Words &words)
	{
		const shared_ptr<const Minable> asteroid = player.Flagship()->GetTargetAsteroid();
		const shared_ptr<const Ship> target = TargetOf(player);
		if(target && Around::IsListed(*target))
		{
			// Of these the display draws the same bars as of the ship of the player.
			AddShip(values, *target, words);
			for(Read::Value &value : values)
			{
				value.name = words("layer: of target", {{"<gauge>", value.name}});
				value.text = words("layer: of target", {{"<gauge>", value.text}});
			}
		}
		else if(target)
		{
			if(target->MaxShields() > 0.)
				Add(values, "display: target shields", {{"<value>", Percent(target->ShieldFraction())}}, words);
			Add(values, "display: target hull", {{"<value>", Percent(target->HullFraction())}}, words, StateOf(*target, words));
		}
		if(target)
		{
			Add(values, "layer: cargo scan", {{"<value>", Begun(player.CargoScanFraction(target))}}, words,
				Reach(player.CanScan(target) & ScanType::CARGO, words));
			Add(values, "layer: outfit scan", {{"<value>", Begun(player.OutfitScanFraction(target))}}, words,
				Reach(player.CanScan(target) & ScanType::OUTFIT, words));
		}
		if(asteroid && !player.Flagship()->GetTargetShip()
				&& (player.CanScan(asteroid) & (ScanType::TACTICAL | ScanType::STRATEGIC)))
			Add(values, "display: target hull", {{"<value>", Percent(asteroid->HullFraction())}}, words);
	}

	void AddWeapons(Values &values, const AmmoDisplay &weapons, const PlayerInfo &player, const Wording::Words &words)
	{
		for(const auto &[weapon, ammo] : weapons.Ammo())
			Add(values, weapon->DisplayName(), Wording::Together({Gauges::Weapon(*weapon, ammo),
				player.SelectedSecondaryWeapons().contains(weapon) ? words("layer: chosen", {}) : string()}),
				weapon->Description());
		// Of a turret that points where it cannot fire the colour changes. That comes and goes as it turns.
		const vector<Hardpoint> &guns = player.Flagship()->Weapons();
		const auto IsLimited = [](const Hardpoint &gun) {
			return gun.GetOutfit() && !gun.GetBaseAttributes().blindspots.empty();
		};
		const auto IsBlind = [&IsLimited](const Hardpoint &gun) { return IsLimited(gun) && gun.IsBlind(); };
		if(const auto blind = ranges::count_if(guns, IsBlind))
			Add(values, "layer: blind turrets", {{"<value>", to_string(blind)},
				{"<most>", to_string(ranges::count_if(guns, IsLimited))}}, words);
	}

	void AddFlying(Values &values, const Ship &ship, const Wording::Words &words)
	{
		const Point way = 60. * ship.Velocity();
		const long speed = lround(way.Length());
		Add(values, "layer: speed", {{"<value>", Format::Number(static_cast<int64_t>(speed))},
			{"<most>", Format::Number(static_cast<int64_t>(lround(60. * ship.MaxVelocity())))}}, words,
			speed ? Lookout::Direction(way.X(), way.Y(), words) : string());
		const Point nose = ship.Facing().Unit();
		Add(values, "layer: facing", {{"<direction>", Lookout::Direction(nose.X(), nose.Y(), words)}}, words);

		const CargoHold &hold = ship.Cargo();
		Add(values, "layer: cargo", {{"<value>", Format::Number(hold.Used())}, {"<most>", Format::Number(hold.Size())}},
			words);
		Add(values, "layer: passengers", {{"<value>", to_string(hold.Passengers())},
			{"<most>", to_string(hold.Passengers() + hold.BunksFree())}}, words);
	}
}



vector<Read::Value> Gauges::Look(const Information &display, const AmmoDisplay &weapons, const PlayerInfo &player,
	const Wording::Words &words)
{
	const bool isLanded = player.GetPlanet();
	Values values;
	if(const Ship *flagship = player.Flagship())
	{
		AddTarget(values, player, words);
		AddShip(values, *flagship, words);
		AddWeapons(values, weapons, player, words);
		Add(values, "display: disabled hull", {{"<value>", Percent(flagship->DisabledHullFraction())}}, words);
		if(!isLanded)
			AddFlying(values, *flagship, words);
		if(const shared_ptr<const Ship> target = TargetOf(player))
			Add(values, "display: target disabled hull", {{"<value>", Percent(target->DisabledHullFraction())}}, words);
		// These are there as far as the scanners of the player reach.
		for(const char *name : {"display: target range", "display: target crew", "display: target gun",
				"display: target turret", "display: target velocity", "display: target acceleration",
				"display: target turnrate"})
			Add(values, name, {{"<value>", Shown(display, name)}}, words);
		const shared_ptr<const Ship> target = TargetOf(player);
		if(!target || !Around::IsListed(*target))
			for(const char *name : {"display: target fuel", "display: target energy", "display: target heat"})
				Add(values, name, {{"<value>", Shown(display, name)}}, words);
	}
	// After a visit to a shop many of these have changed, on a planet where nobody needs them.
	for(Read::Value &value : values)
		value.isQuiet = true;

	Values place;
	for(const char *name : {"display: navigation mode", "display: destination", "display: location", "display: date"})
		Add(place, name, {{"<value>", Shown(display, name)}}, words);
	// The display shortens a large sum, and then a small one that comes in cannot be heard.
	Add(place, "display: credits", {{"<value>", Format::CreditString(player.Accounts().Credits(), false)}}, words);
	values.insert(isLanded ? values.begin() : values.end(), place.begin(), place.end());
	return values;
}



string Gauges::Target(const Information &display, const PlayerInfo &player, const Wording::Words &words)
{
	vector<string> parts;
	for(const char *name : {"display: target name", "display: target type", "display: target government",
			"display: mission target"})
		parts.push_back(words(name, {{"<value>", Shown(display, name)}}));
	const shared_ptr<const Ship> target = player.Flagship()->GetTargetShip();
	if(target && Around::SightOf(*target, player) == Around::Sight::GONE)
		parts.push_back(words("layer: out of sight", {}));
	return Wording::Together(parts);
}



string Gauges::Weapon(const Outfit &weapon, int ammo)
{
	return Wording::Together({weapon.DisplayName(), ammo < 0 ? string() : Format::AmmoCount(ammo)});
}
