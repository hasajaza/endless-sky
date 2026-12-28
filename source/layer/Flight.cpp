/* Flight.cpp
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

#include "Flight.h"

#include "../AI.h"
#include "../AmmoDisplay.h"
#include "Around.h"
#include "../Engine.h"
#include "../GameData.h"
#include "Gauges.h"
#include "Help.h"
#include "Here.h"
#include "../Interface.h"
#include "Keys.h"
#include "Order.h"
#include "../orders/OrderSet.h"
#include "../Outfit.h"
#include "Picture.h"
#include "../PlayerInfo.h"
#include "../Preferences.h"
#include "Read.h"
#include "../Ship.h"
#include "Signs.h"
#include "../StellarObject.h"
#include "Trigger.h"
#include "../Weapon.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>
#include <memory>
#include <ranges>
#include <utility>

using namespace std;



void Flight::Press(const Command &command)
{
	pressed = command;
	if(!command.Has(Command::PREVIOUS_VALUE | Command::NEXT_VALUE | Command::EXPLAIN | Command::SELECT))
		Begin();
	if(command.Has(Command::GO_THERE | Command::SELECT))
		outcome.Press();
}



void Flight::Begin()
{
	reader = Reader();
}



void Flight::Passed(const Command &command)
{
	if(Trigger::IsOne(command))
		pressed = command;
	else
		outcome.Press();
}



void Flight::Open(bool isInSpace)
{
	lookout.Open();
	Begin();
	outcome.Open();
	isLost = false;
	if(!isInSpace)
		isBack = true;
}



bool Flight::IsDead() const
{
	return isDead;
}



void Flight::NeverPause()
{
	canPause = false;
}



vector<string> Flight::Step(Engine &engine, PlayerInfo &player, Command &show, bool isOnTop, bool isAnswered,
	const Wording::Words &words)
{
	const Command command = exchange(pressed, Command());
	// What was to be seen before the landing is no news after it, nor in another game that is loaded; and the ship
	// arrives anew.
	if(player.GetPlanet())
	{
		alarm = Alarm();
		system = nullptr;
		return {};
	}
	if(player.IsDead() || (player.Flagship() && player.Flagship()->IsDestroyed()))
	{
		// Every key but one does nothing any more, and that one is said again then.
		const bool isAsked = command || outcome.IsPending();
		outcome.Open();
		if(isOnTop && (!exchange(isDead, true) || isAsked))
			return {words("layer: dead", {})};
		return {};
	}
	if(!player.Flagship())
		return {};
	isDead = false;
	vector<string> texts;
	if(isOnTop)
		texts = Answers(command, engine, player, show, isAnswered, words);
	if(const auto reasons = Here::Arrival(engine, player, words))
	{
		ranges::copy(*reasons, back_inserter(texts));
		if(canPause && !engine.IsPaused())
			engine.TogglePause();
	}
	ranges::copy(Alarms(engine, player, isOnTop, words), back_inserter(texts));
	return texts;
}



vector<string> Flight::Answers(const Command &command, Engine &engine, PlayerInfo &player, Command &show,
	bool isAnswered, const Wording::Words &words)
{
	vector<string> texts = Chosen(engine, player, words);
	if(exchange(isBack, false))
		texts.insert(texts.begin(), Here::Name(engine, player, words));
	texts.push_back(Armed(engine, player, words));
	texts.push_back(Ordered(player, words));
	if(command)
		texts.insert(texts.begin(), Follow(command, engine, player, show, words));
	const bool isSaid = isAnswered || ranges::any_of(texts, [](const string &text) { return !text.empty(); });
	texts.push_back(outcome.Step(Now(engine, player, words), isSaid, words));
	return texts;
}



vector<string> Flight::Alarms(Engine &engine, const PlayerInfo &player, bool isOnTop, const Wording::Words &words)
{
	const Interface &tuning = *GameData::Interfaces().Get("layer");
	return alarm.Step(Signs::Look(engine, player, words), !isOnTop || engine.IsPaused(),
		static_cast<int>(tuning.GetValue("news again")), static_cast<int>(tuning.GetValue("next attack")), words);
}



Outcome::State Flight::Now(Engine &engine, const PlayerInfo &player, const Wording::Words &words)
{
	vector<const void *> chosen = Around::Chosen(player);
	for(const weak_ptr<Ship> &ship : player.SelectedEscorts())
		chosen.push_back(ship.lock().get());
	ranges::copy(player.SelectedSecondaryWeapons(), back_inserter(chosen));

	const Ship &flagship = *player.Flagship();
	const Command &autopilot = engine.GetAI().Autopilot();
	// Of a landing the game only says nothing when the ship is above the planet already.
	string course;
	const StellarObject *stellar = flagship.GetTargetStellar();
	if(autopilot.Has(Command::LAND) && stellar && flagship.Position().Distance(stellar->Position()) < stellar->Radius())
		course = words("layer: lands", {{"<name>", stellar->DisplayName()}});
	else if(autopilot.Has(Command::BOARD) && flagship.GetTargetShip())
		course = words("layer: boards", {{"<name>", Around::NameOf(*flagship.GetTargetShip())}});
	return {chosen, course, static_cast<bool>(autopilot), static_cast<int>(lround(100. * Preferences::ViewZoom()))};
}



string Flight::Armed(const Engine &engine, const PlayerInfo &player, const Wording::Words &words)
{
	map<const Outfit *, int> now;
	for(const auto &[weapon, ammo] : engine.Weapons().Ammo())
		if(player.SelectedSecondaryWeapons().contains(weapon))
			now.emplace(weapon, ammo);
	const auto old = exchange(armed, now);
	const bool isChosen = outcome.IsPending() && !ranges::equal(old | views::keys, now | views::keys);
	if(isChosen && now.empty())
		return words("layer: no weapon chosen", {});
	vector<string> texts;
	for(const auto &[weapon, ammo] : now)
	{
		// What fires with fuel has some again a moment later.
		const auto before = old.find(weapon);
		const bool isGone = !ammo && before != old.end() && before->second && weapon->GetWeapon()->Ammo();
		if(isChosen || isGone)
			texts.push_back(Gauges::Weapon(*weapon, ammo));
	}
	return Wording::Sentences(texts);
}



void Flight::Arm(const Engine &engine, PlayerInfo &player) const
{
	if(!reader.Staying())
		return;
	// Several can have the same name.
	size_t before = reader.Staying()->number;
	for(const Outfit *weapon : engine.Weapons().Ammo() | views::keys)
		if(weapon->DisplayName() == reader.Staying()->name && !before--)
			player.ToggleAnySecondary(weapon);
}



string Flight::Ordered(const PlayerInfo &player, const Wording::Words &words)
{
	// Two of them can have the same name.
	vector<const void *> now;
	for(const weak_ptr<Ship> &ship : player.SelectedEscorts())
		now.push_back(ship.lock().get());
	if(now == exchange(ordered, now))
		return {};
	const string names = Around::Commanded(player);
	return words(names.empty() ? "layer: orders to all" : "layer: orders to", {{"<names>", names}});
}



vector<string> Flight::Chosen(Engine &engine, const PlayerInfo &player, const Wording::Words &words)
{
	const vector<const void *> old = exchange(chosen, Around::Chosen(player));
	// That of its order can be out of scanner range, and then it is no target.
	const OrderSet *orders = engine.GetAI().OrdersOf(*player.Flagship());
	const shared_ptr<const Minable> ordered = orders ? orders->GetTargetAsteroid() : nullptr;
	const weak_ptr<const Minable> mined = exchange(asteroid, ordered ? ordered : player.Flagship()->GetTargetAsteroid());
	const bool isBroken = exchange(isMining, !asteroid.expired()) && mined.expired();
	// What is chosen on arrival is behind the key that says where the ship is, and the game has named the system.
	if(exchange(system, player.GetSystem()) != player.GetSystem())
	{
		lookout.Open();
		isLost = false;
		isBack = false;
		return {};
	}
	const bool wasLost = exchange(isLost, false);
	if(wasLost && !chosen[Around::SHIP])
		return {words("layer: no target", {})};
	vector<string> texts;
	if(isBroken)
		texts.push_back(words("layer: breaks", {}));
	if(chosen == old)
		return texts;

	const vector<Thing> things = Around::Look(engine, player, words);
	// What comes by itself, an asteroid that the scanner reaches, does not take her away from where she is.
	const bool isToFollow = outcome.IsPending() || !lookout.At(things);
	for(size_t i = 0; i < old.size(); ++i)
		if(chosen[i] && chosen[i] != old[i])
			texts.push_back(isToFollow ? lookout.Follow(things, chosen[i], words)
				: Lookout::Tell(things, chosen[i], words));
	isLost = texts.empty() && !chosen[Around::SHIP] && old[Around::SHIP];
	return texts;
}



string Flight::Follow(const Command &command, Engine &engine, PlayerInfo &player, Command &show,
	const Wording::Words &words)
{
	if(command.Has(Command::WHERE))
		return Wording::Sentences({Here::Tell(engine, player, words), Help::Ways("MainPanel", words)});
	if(command.Has(Command::SELECT))
	{
		Arm(engine, player);
		return {};
	}
	if(Trigger::IsOne(command))
		return Trigger::Refusal(command, engine, player, words);
	const vector<Thing> things = Around::Look(engine, player, words);
	if(!Keys::IsLook(command))
		return Value(command, things, engine, player, words);
	const Thing *thing = lookout.At(things);
	if(command.Has(Command::NEXT_KIND | Command::PREVIOUS_KIND))
		return lookout.Turn(things, command.Has(Command::NEXT_KIND), words);
	// Enter works on what was said last, so first there has to be something.
	if(!command.Has(Command::GO_THERE) || !thing)
		return lookout.Go(things, !command.Has(Command::PREVIOUS_THING), words);
	const string text = Order::Give(*thing, command.Has(Command::SHIFT), engine, player, show, words);
	// She knows what was chosen for it.
	chosen = Around::Chosen(player);
	return text;
}



string Flight::Value(const Command &command, const vector<Thing> &things, const Engine &engine,
	const PlayerInfo &player, const Wording::Words &words)
{
	const vector<const void *> targets = Around::Chosen(player);
	Read now(Picture(), words);
	now.row = Lookout::Tell(things, targets[Around::SHIP] ? targets[Around::SHIP] : targets[Around::ASTEROID], words);
	// One that is not around her the display still names; or it says "no target".
	if(now.row.empty())
		now.row = Gauges::Target(engine.Display(), player, words);
	now.Insert(now.values.end(), Gauges::Look(engine.Display(), engine.Weapons(), player, words));
	if(command.Has(Command::EXPLAIN))
		return Wording::Plain(reader.Explanation(now));
	const bool isForward = command.Has(Command::NEXT_VALUE);
	const string text = reader.Value(now, isForward);
	// Where nothing comes before it, that asks for the target, for it goes on moving.
	return text.empty() && !isForward ? now.row : text;
}
