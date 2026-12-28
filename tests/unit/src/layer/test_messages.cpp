/* test_messages.cpp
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

#include "es-test.hpp"

// Include only the tested class's header.
#include "../../../../source/Messages.h"

// ... and any system includes needed for the test file.
#include "../../../../source/AI.h"
#include "../../../../source/CollisionSet.h"
#include "../../../../source/CollisionType.h"
#include "../../../../source/Command.h"
#include "../../../../source/DamageDealt.h"
#include "../../../../source/DamageProfile.h"
#include "datanode-factory.h"
#include "../../../../source/Engine.h"
#include "../../../../source/Flotsam.h"
#include "../../../../source/GameData.h"
#include "../../../../source/layer/Layer.h"
#include "../../../../source/Minable.h"
#include "../../../../source/orders/Orders.h"
#include "../../../../source/orders/OrderSet.h"
#include "../../../../source/Outfit.h"
#include "../../../../source/Personality.h"
#include "pilot.h"
#include "../../../../source/Point.h"
#include "../../../../source/Preferences.h"
#include "saved.h"
#include "../../../../source/Ship.h"
#include "../../../../source/UniverseObjects.h"
#include "../../../../source/Visual.h"
#include "../../../../source/Weapon.h"

#include <algorithm>
#include <iterator>
#include <list>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace { // test namespace

// #region mock data
constexpr int MANY = 4000;
const Message::Category CATEGORY{};

void AddMany(const std::string &name)
{
	for(int i = 0; i < MANY; ++i)
		Messages::Add({name + std::to_string(i), &CATEGORY});
}

using Texts = std::vector<std::wstring>;

// What reached NVDA. Its functions are given nothing that could hold this.
Texts &Reached()
{
	static Texts texts;
	return texts;
}

unsigned long Speak(const wchar_t *text)
{
	Reached().emplace_back(text);
	return 0;
}

unsigned long Cancel()
{
	return 0;
}

unsigned long Braille(const wchar_t * /* text */)
{
	return 0;
}

const Voice::Nvda NVDA = {Cancel, Speak, Braille};

// What was said since the last time.
Texts Said()
{
	Layer::Get().voice.Step();
	return std::exchange(Reached(), {});
}

// From here on it is heard what the layer of the game says.
void Listen()
{
	World();
	Messages::Reset();
	Layer::Get().voice.Through(NVDA);
	Said();
}

bool IsLogged(const std::string &end)
{
	return std::ranges::any_of(Messages::GetLog(), [&end](const auto &entry) { return entry.first.ends_with(end); });
}

bool IsEnding(const Texts &texts, const std::string &end)
{
	return std::ranges::any_of(texts, [&end](const std::wstring &text) {
		return text.ends_with(std::wstring(end.begin(), end.end()));
	});
}

// The orders that the game gives to these ships, without the rest of its engine.
struct Steering {
	explicit Steering(PlayerInfo &player) : player(player), ai(player, ships, minables, flotsam, collisions) {}

	// What is said when the player presses the key for it, with a system that was seen ahead.
	Texts Jump()
	{
		player.Visit(*GameData::Systems().Get("There"));
		Command jump = Command::JUMP;
		Command command;
		ai.MovePlayer(*player.Flagship(), jump, command);
		return Said();
	}

	// What is said in one frame of the game, at this key.
	Texts Frame(Command key = {})
	{
		ai.UpdateKeys(player, key);
		ai.Step(key);
		return Said();
	}

	// Whether the ship of the player brakes by itself.
	bool IsStopping() const
	{
		return ai.Autopilot().Has(Command::STOP);
	}


	PlayerInfo &player;
	std::list<std::shared_ptr<Ship>> ships;
	std::list<std::shared_ptr<Minable>> minables;
	std::list<std::shared_ptr<Flotsam>> flotsam;
	CollisionSet collisions{256u, 32u, CollisionType::SHIP};
	AI ai;
};

// A player whose own ship is on orders, and flies.
struct Commander : Pilot {
	explicit Commander(const std::string &model = "Test") : Pilot(model), orders(player)
	{
		Listen();
		player.Flagship()->SetVelocity(Point(0., -3.));
		orders.ships = {player.FlagshipPtr()};
	}

	// The ship jumps along this route, the last one first, and comes out of the first jump: what is said then.
	Texts Arrives(const std::vector<const System *> &route)
	{
		player.Visit(*route.back());
		player.TravelPlan() = route;
		orders.Frame(Command::JUMP);
		constexpr int MINUTE = 3600;
		std::vector<Visual> visuals;
		Ship &flagship = *player.Flagship();
		for(int frame = 0; frame < MINUTE && flagship.GetSystem() == player.GetSystem(); ++frame)
		{
			orders.Frame();
			flagship.Move(visuals, orders.flotsam);
		}
		REQUIRE( flagship.GetSystem() == route.back() );
		// This the engine does.
		player.SetSystem(*route.back());
		player.PopTravel();
		return orders.Frame();
	}


	Steering orders;
};

// A merchant that is shot at gives up its cargo, with a word to whoever does it: is that heard?
bool IsHeard(bool isByPlayer, const std::string &traits = "appeasing")
{
	Listen();
	Pilot pilot;
	const std::shared_ptr<Ship> merchant = pilot.Target("Raider");
	merchant->SetGovernment(GameData::Governments().Get(isByPlayer ? "Pirate" : "Merchant"));
	Personality personality;
	personality.Load(AsDataNode("personality " + traits));
	merchant->SetPersonality(personality);
	merchant->Cargo().SetSize(10);
	merchant->Cargo().Add("Food", 10);
	const Weapon &cannon = *GameData::Outfits().Get("Cannon")->GetWeapon();
	merchant->TakeDamage(DamageProfile(*merchant, cannon, 1.).CalculateDamage(), nullptr);
	const std::shared_ptr<Ship> foe = isByPlayer ? pilot.player.FlagshipPtr() : pilot.Target("Raider");
	if(!isByPlayer)
		foe->SetGovernment(GameData::Governments().Get("Pirate"));
	foe->SetTargetShip(merchant);

	Steering orders(pilot.player);
	orders.ships = {merchant, foe};
	Command none;
	orders.ai.Step(none);
	const std::string plea = "Please, just take my cargo and leave me alone.";
	REQUIRE( IsLogged(plea) );
	return IsEnding(Said(), plea);
}

// One of the ships in this system says this, as they do now and then: is that heard?
bool IsHeardAround(const std::string &hail, const std::string &government, bool isDisabled, bool isWanted = false)
{
	Listen();
	Preferences::Set(Preferences::SHIP_CHATTER, isWanted);
	Pilot pilot;
	pilot.player.SetSystem(*GameData::Systems().Get("Busy"));
	pilot.player.Flagship()->SetSystem(pilot.player.GetSystem());
	Engine engine(pilot.player);
	// About every ten seconds of the game one of them speaks.
	for(int i = 0; i < 20000 && !IsLogged(hail); ++i)
	{
		engine.Go();
		engine.Wait();
		// A fleet begins in the system beside this one, and here it does not have to fly.
		for(const std::shared_ptr<Ship> &ship : engine.Ships())
		{
			ship->SetSystem(pilot.player.GetSystem());
			ship->SetGovernment(GameData::Governments().Get(government));
			if(isDisabled)
				ship->Disable();
		}
		engine.Step(true);
	}
	REQUIRE( IsLogged(hail) );
	return IsEnding(Said(), hail);
}
// #endregion mock data



// #region unit tests
TEST_CASE( "The engine and the player's keys add messages at the same time", "[layer][messages]" ) {
	// It holds what may be replaced in a text, and GameData keeps pointing at it.
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Messages::Reset();
	std::thread engine(AddMany, "engine ");
	AddMany("key ");
	engine.join();
	constexpr int ALL = 2 * MANY;
	CHECK( Messages::GetLog().size() == ALL );
	const auto IsOfKey = [](const auto &entry) { return entry.first.starts_with("key "); };
	CHECK( std::ranges::count_if(Messages::GetLog(), IsOfKey) == MANY );
	Messages::Reset();
}

TEST_CASE( "What the game shows is said each time, whatever it is and however long", "[layer][messages]" ) {
	Listen();
	const std::string text = "Engaging fleet autopilot to jump to the _Sol system. Your fleet will jump when ready.";
	for(int i = 0; i < 4; ++i)
		Messages::Add({text, GameData::MessageCategories().Get("normal")});
	CHECK( Said() == Texts(4, L"Engaging fleet autopilot to jump to the Sol system. Your fleet will jump when ready.") );
}

TEST_CASE( "What is there already is not said again, nor what is only for the log", "[layer][messages]" ) {
	Listen();
	// The game adds it at every frame, and shows it from the next one on.
	for(int i = 0; i < 4; ++i)
	{
		Messages::Add(*GameData::Messages().Get("overheated"));
		Messages::Add(*GameData::Messages().Get("overheated"));
		Messages::Get(i, 1);
	}
	CHECK( Said() == Texts{L"Your ship has overheated."} );
	Messages::Add({"The log alone.", GameData::MessageCategories().Get("log only")});
	CHECK( Said().empty() );
	CHECK( IsLogged("The log alone.") );
}

TEST_CASE( "What other ships say to nobody is only for the log, unless it is asked for", "[layer][messages]" ) {
	CHECK_FALSE( IsHeardAround("Nice day.", "Merchant", false) );
	CHECK_FALSE( IsHeardAround("We surrender.", "Pirate", true) );
	CHECK( IsHeardAround("Nice day.", "Merchant", false, true) );
}

TEST_CASE( "A friend that lies still is heard when it asks for help", "[layer][messages]" ) {
	CHECK( IsHeardAround("Patch us up.", "Merchant", true) );
}

TEST_CASE( "Who gives up its cargo to the player is heard, and to another only as chatter", "[layer][messages]" ) {
	CHECK( IsHeard(true) );
	CHECK_FALSE( IsHeard(false) );
	// One that flies along on a mission.
	CHECK( IsHeard(false, "appeasing escort") );
}

TEST_CASE( "A jump without a route says so, and one along a route does not", "[layer][messages]" ) {
	Listen();
	Pilot pilot;
	Steering orders(pilot.player);
	const Texts texts = orders.Jump();
	REQUIRE( texts.size() == 2 );
	CHECK( texts[0].starts_with(L"No route, ") );
	CHECK( texts[1].starts_with(L"Engaging autopilot ") );
	pilot.player.TravelPlan().push_back(GameData::Systems().Get("There"));
	CHECK( orders.Jump().size() == 1 );
}

TEST_CASE( "A route that leads nowhere any more is said to be gone", "[layer][messages]" ) {
	Listen();
	Pilot pilot;
	Engine engine(pilot.player);
	// No link leads there.
	const System &away = *GameData::Systems().Get("Busy");
	const auto Plan = [&pilot, &engine](const System &end) {
		pilot.player.TravelPlan() = {&end};
		pilot.player.SetTravelDestination(GameData::Planets().Get("Home"));
		engine.Step(true);
		return Said();
	};
	CHECK( Plan(away) == Texts{L"Your route is gone: unexplored system."} );
	CHECK_FALSE( pilot.player.HasTravelPlan() );
	CHECK_FALSE( pilot.player.TravelDestination() );
	Messages::Reset();
	pilot.player.Visit(away);
	CHECK( Plan(away) == Texts{L"Your route is gone: Busy."} );
	const System &near = *GameData::Systems().Get("There");
	pilot.player.Visit(near);
	CHECK( Plan(near).empty() );
	CHECK( pilot.player.HasTravelPlan() );
}

TEST_CASE( "A ship without fuel hears that, and nothing of a route", "[layer][messages]" ) {
	Listen();
	Pilot pilot;
	Steering orders(pilot.player);
	Ship &flagship = *pilot.player.Flagship();
	flagship.TransferFuel(flagship.Attributes().Get("fuel capacity"), nullptr);
	const Texts texts = orders.Jump();
	REQUIRE( texts.size() == 2 );
	CHECK( texts[0].starts_with(L"Engaging autopilot ") );
	CHECK( texts[1].starts_with(L"You do not have enough fuel ") );
}

TEST_CASE( "The ship of the player stops when its order to attack is done", "[layer][messages]" ) {
	World();
	Commander pilot;
	const std::shared_ptr<Ship> enemy = pilot.Target("Raider");
	enemy->SetGovernment(GameData::Governments().Get("Pirate"));
	pilot.orders.ai.IssueShipTarget(enemy);
	CHECK( pilot.orders.Frame() == Texts{L"Your flagship is focusing fire on \"Quicksilver\"."} );
	CHECK_FALSE( pilot.orders.IsStopping() );
	enemy->Disable();
	CHECK( pilot.orders.Frame() == Texts{L"Coming to a stop."} );
	CHECK( pilot.orders.IsStopping() );
	CHECK( pilot.orders.Frame().empty() );
}

TEST_CASE( "The ship of the player stops when there is nothing left to pick up", "[layer][messages]" ) {
	World();
	Commander pilot;
	pilot.orders.flotsam = {std::make_shared<Flotsam>("Food", 1)};
	pilot.orders.ai.IssueHarvest();
	pilot.orders.Frame();
	CHECK( pilot.orders.Frame().empty() );
	CHECK_FALSE( pilot.orders.IsStopping() );
	pilot.orders.flotsam.clear();
	CHECK( pilot.orders.Frame() == Texts{L"Your ship can pick up nothing more here.", L"Coming to a stop."} );
	CHECK( pilot.orders.IsStopping() );
	CHECK( pilot.orders.Frame().empty() );
}

TEST_CASE( "A ship of the player that fits in a bay goes for a box as any other", "[layer][messages]" ) {
	World();
	Commander pilot("Wasp");
	pilot.player.Flagship()->Cargo().SetSize(5);
	pilot.orders.flotsam = {std::make_shared<Flotsam>("Food", 1)};
	pilot.orders.ai.IssueHarvest();
	for(int i = 0; i < 3; ++i)
	{
		pilot.orders.Frame();
		CHECK( pilot.player.Flagship()->GetTargetFlotsam() );
	}
}

TEST_CASE( "The fleet is told to pick up no longer, also when the ship of the player is done", "[layer][messages]" ) {
	World();
	Commander pilot;
	pilot.Escort("Wing");
	pilot.orders.Frame(Command::HARVEST);
	CHECK( pilot.orders.ai.OrdersOf(*pilot.player.Flagship()) == nullptr );
	CHECK( pilot.orders.Frame(Command::HARVEST) == Texts{L"Your fleet is no longer preparing to harvest."} );
	pilot.orders.Frame(Command::HARVEST);
	CHECK( pilot.orders.Frame(Command::HARVEST) == Texts{L"Your fleet is no longer preparing to harvest."} );
}

TEST_CASE( "The ship of the player stops when its order is taken back, or has another target", "[layer][messages]" ) {
	World();
	for(const bool isByKey : {true, false})
	{
		Commander pilot;
		const std::shared_ptr<Ship> enemy = pilot.Target("Raider");
		enemy->SetGovernment(GameData::Governments().Get("Pirate"));
		pilot.orders.Frame(Command::FIGHT);
		REQUIRE( pilot.orders.ai.OrdersOf(*pilot.player.Flagship()) );
		if(!isByKey)
			pilot.orders.ai.ClearFlagshipTargetOrders();
		pilot.orders.Frame(isByKey ? Command::FIGHT : Command());
		CHECK( pilot.orders.IsStopping() );
	}
}

TEST_CASE( "A key of the autopilot that comes to nothing stops only who was on its way", "[layer][messages]" ) {
	World();
	Commander pilot;
	// There is nothing to board.
	CHECK( pilot.orders.Frame(Command::BOARD).empty() );
	CHECK_FALSE( pilot.orders.IsStopping() );
	const std::shared_ptr<Ship> enemy = pilot.Target("Raider");
	enemy->SetGovernment(GameData::Governments().Get("Pirate"));
	pilot.orders.Frame(Command::FIGHT);
	CHECK( pilot.orders.Frame(Command::BOARD) == Texts{L"Disengaging autopilot.", L"Coming to a stop."} );
	CHECK( pilot.orders.IsStopping() );
}

TEST_CASE( "Who steers takes the ship over without its coming to a stop", "[layer][messages]" ) {
	World();
	Commander pilot;
	const std::shared_ptr<Ship> enemy = pilot.Target("Raider");
	enemy->SetGovernment(GameData::Governments().Get("Pirate"));
	pilot.orders.Frame(Command::FIGHT);
	CHECK( pilot.orders.Frame(Command::LEFT) == Texts{L"Disengaging autopilot."} );
	CHECK( pilot.orders.Frame().empty() );
	CHECK_FALSE( pilot.orders.IsStopping() );
}

TEST_CASE( "A ship that holds its fire goes on doing so when another target ends its order", "[layer][messages]" ) {
	World();
	Commander pilot("Gunner");
	// The player knows of the scanners of who comes in.
	pilot.Escort("Scout", "Gunner");
	const std::shared_ptr<Ship> enemy = pilot.Target("Raider");
	enemy->SetGovernment(GameData::Governments().Get("Pirate"));
	pilot.orders.Frame(Command::HOLD_FIRE);
	pilot.orders.Frame(Command::SCAN_ORDER);
	const Ship &flagship = *pilot.player.Flagship();
	REQUIRE( pilot.orders.ai.OrdersOf(flagship)->Has(Orders::Types::SCAN) );
	pilot.orders.ai.ClearFlagshipTargetOrders();
	REQUIRE( pilot.orders.ai.OrdersOf(flagship) );
	CHECK( pilot.orders.ai.OrdersOf(flagship)->Has(Orders::Types::HOLD_FIRE) );
	CHECK_FALSE( pilot.orders.ai.OrdersOf(flagship)->Has(Orders::Types::SCAN) );
}

TEST_CASE( "A ship that attacks goes on firing while the player looks at a friend", "[layer][messages]" ) {
	World();
	Commander pilot("Gunner");
	const std::shared_ptr<Ship> enemy = pilot.Target("Raider");
	enemy->SetGovernment(GameData::Governments().Get("Pirate"));
	Ship &flagship = *pilot.player.Flagship();
	flagship.Place(enemy->Position() + Point(0., 200.));
	flagship.SetTargetShip(enemy);
	pilot.orders.ships.push_back(enemy);
	const auto IsFiring = [&flagship] { return flagship.FiringCommands().HasFire(0); };
	pilot.orders.Frame(Command::FIGHT);
	REQUIRE( IsFiring() );
	pilot.orders.ships.push_back(pilot.Target("Raider"));
	pilot.orders.Frame();
	CHECK( IsFiring() );
}

TEST_CASE( "A ship that finishes off another goes on firing while the player looks at a friend", "[layer][messages]" ) {
	World();
	Commander pilot("Gunner");
	const std::shared_ptr<Ship> wreck = pilot.Target("Raider");
	wreck->SetGovernment(GameData::Governments().Get("Pirate"));
	wreck->Disable();
	Ship &flagship = *pilot.player.Flagship();
	flagship.Place(wreck->Position() + Point(0., 200.));
	flagship.SetTargetShip(wreck);
	pilot.orders.ships.push_back(wreck);
	const auto IsFiring = [&flagship] { return flagship.FiringCommands().HasFire(0); };
	pilot.orders.Frame();
	REQUIRE_FALSE( IsFiring() );
	pilot.orders.Frame(Command::FIGHT);
	REQUIRE( IsFiring() );
	pilot.orders.ships.push_back(pilot.Target("Raider"));
	pilot.orders.Frame();
	CHECK( IsFiring() );
}

TEST_CASE( "A ship that mines leaves the player the ship that is targeted", "[layer][messages]" ) {
	World();
	Commander pilot;
	const auto asteroid = std::make_shared<Minable>();
	pilot.orders.ai.IssueAsteroidTarget(asteroid);
	const std::shared_ptr<Ship> merchant = pilot.Target("Raider");
	pilot.orders.Frame();
	CHECK( pilot.player.Flagship()->GetTargetShip() == merchant );
	REQUIRE( pilot.orders.ai.OrdersOf(*pilot.player.Flagship()) );
	CHECK( pilot.orders.ai.OrdersOf(*pilot.player.Flagship())->Has(Orders::Types::MINE) );
}

TEST_CASE( "The order to scan a ship is over once the player targets another", "[layer][messages]" ) {
	World();
	Commander pilot("Gunner");
	pilot.Escort("Scout", "Gunner");
	const std::shared_ptr<Ship> scanned = pilot.Target("Raider");
	pilot.orders.Frame(Command::SCAN_ORDER);
	pilot.orders.Frame();
	REQUIRE( pilot.orders.ai.OrdersOf(*pilot.player.Flagship()) );
	const std::shared_ptr<Ship> other = pilot.Target("Raider");
	CHECK( pilot.orders.Frame() == Texts{L"Coming to a stop."} );
	CHECK( pilot.orders.IsStopping() );
	CHECK( pilot.orders.ai.OrdersOf(*pilot.player.Flagship()) == nullptr );
}

TEST_CASE( "A ship that is sent to another system stops if it has no fuel to get there", "[layer][messages]" ) {
	World();
	for(const bool hasFuel : {true, false})
	{
		Commander pilot;
		Ship &flagship = *pilot.player.Flagship();
		// For one jump, or for none.
		flagship.TransferFuel(flagship.Attributes().Get("fuel capacity") - (hasFuel ? 100. : 0.), nullptr);
		// Where nothing is to land on for more.
		const System &there = *GameData::Systems().Get("There");
		pilot.player.SetSystem(there);
		flagship.SetSystem(&there);
		const System &here = *GameData::Systems().Get("Here");
		pilot.player.Visit(here);
		// It is on its way already.
		pilot.orders.ai.IssueMoveTarget(Point(0., -5000.), &there);
		pilot.orders.Frame();
		pilot.orders.ai.IssueMoveTarget(Point(), &here);
		Said();
		constexpr int MINUTE = 3600;
		std::vector<Visual> visuals;
		Texts texts;
		for(int frame = 0; frame < MINUTE && texts.empty() && flagship.GetSystem() != &here; ++frame)
		{
			texts = pilot.orders.Frame();
			flagship.Move(visuals, pilot.orders.flotsam);
		}
		CHECK( (flagship.GetSystem() == &here) == hasFuel );
		CHECK( pilot.orders.IsStopping() == !hasFuel );
		if(!hasFuel)
			CHECK( texts == Texts{L"You do not have enough fuel to make a hyperspace jump.", L"Coming to a stop."} );
	}
}

TEST_CASE( "A jump of the fleet that fails does so once, however long its keys are held", "[layer][messages]" ) {
	World();
	Loaded pilot;
	pilot.Place();
	Ship &flagship = *pilot.player.Flagship();
	flagship.TransferFuel(flagship.Attributes().Get("fuel capacity"), nullptr);
	pilot.player.Visit(*GameData::Systems().Get("There"));
	Listen();
	Texts texts;
	for(int i = 0; i < 5; ++i)
	{
		pilot.engine.QueueCommand(Command::SHIFT | Command::JUMP);
		pilot.engine.Go();
		pilot.engine.Wait();
		pilot.engine.Step(true);
		std::ranges::copy(Said(), std::back_inserter(texts));
	}
	const auto IsNoFuel = [](const std::wstring &text) { return text.starts_with(L"You do not have enough fuel "); };
	CHECK( std::ranges::count_if(texts, IsNoFuel) == 1 );
}

TEST_CASE( "The ship of the player stops when the other can be boarded no longer", "[layer][messages]" ) {
	World();
	Commander pilot;
	const std::shared_ptr<Ship> wreck = pilot.Target("Raider");
	wreck->SetGovernment(GameData::Governments().Get("Pirate"));
	wreck->Disable();
	pilot.orders.Frame(Command::BOARD);
	CHECK( pilot.orders.ai.Autopilot().Has(Command::BOARD) );
	wreck->Recharge();
	CHECK( pilot.orders.Frame() == Texts{L"Coming to a stop."} );
	CHECK( pilot.orders.IsStopping() );
}

TEST_CASE( "The ship of the player stops where its route ends", "[layer][messages]" ) {
	World();
	Commander pilot;
	CHECK( pilot.Arrives({GameData::Systems().Get("There")}) == Texts{L"Coming to a stop."} );
	CHECK( pilot.orders.IsStopping() );
	CHECK( pilot.orders.Frame().empty() );
}

TEST_CASE( "A ship that brakes where its route ends is sent on without another word", "[layer][messages]" ) {
	World();
	Commander pilot;
	pilot.Arrives({GameData::Systems().Get("There")});
	pilot.player.TravelPlan() = {GameData::Systems().Get("Here")};
	CHECK( pilot.orders.Frame(Command::JUMP) == Texts{L"Engaging autopilot to jump to the Here system."} );
	// Who steers takes over, and hears it.
	pilot.orders.Frame(Command::STOP);
	CHECK( pilot.orders.Frame(Command::LEFT) == Texts{L"Disengaging autopilot."} );
}

TEST_CASE( "The ship of the player stops where its fuel ends", "[layer][messages]" ) {
	World();
	Commander pilot;
	pilot.player.Flagship()->TransferFuel(150., nullptr);
	// Back again, for that there is too little.
	const Texts texts = pilot.Arrives({pilot.player.GetSystem(), GameData::Systems().Get("There")});
	REQUIRE( texts.size() == 2 );
	CHECK( texts[0].starts_with(L"You do not have enough fuel ") );
	CHECK( texts[1] == L"Coming to a stop." );
	CHECK( pilot.orders.IsStopping() );
}

TEST_CASE( "A ship that brakes lies still in the end, whatever its speed was", "[layer][messages]" ) {
	World();
	constexpr int SPEEDS = 100;
	constexpr int MINUTE = 3600;
	for(int i = 1; i <= SPEEDS; ++i)
	{
		Commander pilot("Racer");
		Ship &flagship = *pilot.player.Flagship();
		flagship.SetVelocity(Point(.0013 * i, -.0029 * i));
		pilot.orders.Frame(Command::STOP);
		REQUIRE( pilot.orders.IsStopping() );
		std::vector<Visual> visuals;
		for(int frame = 0; frame < MINUTE && pilot.orders.IsStopping(); ++frame)
		{
			flagship.Move(visuals, pilot.orders.flotsam);
			pilot.orders.Frame();
		}
		CHECK_FALSE( pilot.orders.IsStopping() );
		CHECK( flagship.Velocity().Length() <= Ship::VELOCITY_ZERO );
	}
}

TEST_CASE( "Holding fire or no longer does not end the order to fly somewhere", "[layer][messages]" ) {
	World();
	Commander pilot;
	pilot.orders.ai.IssueMoveTarget(Point(0., -5000.), pilot.player.GetSystem());
	pilot.orders.Frame();
	for(int i = 0; i < 2; ++i)
	{
		pilot.orders.Frame(Command::HOLD_FIRE);
		CHECK_FALSE( pilot.orders.IsStopping() );
	}
	// Whoever takes over the ship hears that the order is gone, and it does not brake.
	CHECK( pilot.orders.Frame(Command::LEFT) == Texts{L"Disengaging autopilot."} );
	CHECK( pilot.orders.Frame().empty() );
	CHECK_FALSE( pilot.orders.IsStopping() );
}

TEST_CASE( "The order to scan a ship that is scanned already changes nothing", "[layer][messages]" ) {
	World();
	Commander pilot;
	const std::shared_ptr<Ship> target = pilot.Target();
	const std::shared_ptr<Ship> scout = pilot.Escort("Scout");
	CHECK( IsEnding(pilot.orders.Frame(Command::SCAN_ORDER), "scanning \"Quicksilver\".") );
	scout->SetTargetShip(target);
	scout->SetCommands(Command::SCAN);
	// No scan takes longer than ten seconds.
	for(int i = 0; i < 600; ++i)
		scout->Scan(pilot.player);
	pilot.orders.ai.IssueMoveTarget(Point(0., -5000.), pilot.player.GetSystem());
	pilot.orders.Frame();
	CHECK( pilot.orders.Frame(Command::SCAN_ORDER).empty() );
	CHECK_FALSE( pilot.orders.IsStopping() );
}

TEST_CASE( "A group that is chosen leaves the target of the player, but no ship of its own", "[layer][messages]" ) {
	World();
	Pilot pilot;
	PlayerInfo &player = pilot.player;
	const std::shared_ptr<Ship> wing = pilot.Escort("Wing");
	const std::shared_ptr<Ship> other = pilot.Escort("Other");
	player.SelectEscort(wing.get(), false);
	player.SetEscortGroup(1);
	const std::shared_ptr<Ship> enemy = pilot.Target();
	player.SelectEscortGroup(1, false);
	CHECK( player.SelectedEscorts().size() == 1 );
	CHECK( player.Flagship()->GetTargetShip() == enemy );
	player.Flagship()->SetTargetShip(other);
	player.SelectEscortGroup(1, false);
	CHECK( !player.Flagship()->GetTargetShip() );
}

TEST_CASE( "Who is parked or destroyed is not chosen with its group", "[layer][messages]" ) {
	World();
	Pilot pilot;
	PlayerInfo &player = pilot.player;
	const std::shared_ptr<Ship> wing = pilot.Escort("Wing");
	player.SelectEscort(wing.get(), false);
	player.SetEscortGroup(1);
	wing->SetIsParked(true);
	player.SelectEscortGroup(1, false);
	CHECK( player.SelectedEscorts().empty() );
	wing->SetIsParked(false);
	player.SelectEscortGroup(1, false);
	CHECK( player.SelectedEscorts().size() == 1 );
	wing->Destroy();
	player.SelectEscortGroup(1, false);
	CHECK( player.SelectedEscorts().empty() );
}

TEST_CASE( "Who is lost with its carrier is not chosen any more", "[layer][messages]" ) {
	World();
	Pilot pilot;
	PlayerInfo &player = pilot.player;
	const std::shared_ptr<Ship> hive = pilot.Escort("Hive One", "Hive");
	const std::shared_ptr<Ship> wasp = pilot.Escort("Wasp One", "Wasp");
	Engine engine(player);
	engine.Place();
	REQUIRE( hive->Carry(wasp) );
	player.SelectEscort(wasp.get(), false);
	hive->Destroy();
	constexpr int MINUTE = 3600;
	for(int i = 0; i < MINUTE && !player.SelectedEscorts().empty(); ++i)
	{
		engine.Go();
		engine.Wait();
		engine.Step(true);
	}
	CHECK( player.SelectedEscorts().empty() );
}

TEST_CASE( "A formation says what it looks like", "[layer][messages]" ) {
	Listen();
	Pilot pilot;
	pilot.Escort("Wing");
	Steering orders(pilot.player);
	// Each time, for it is the answer to a key.
	for(int i = 0; i < 2; ++i)
	{
		orders.ai.IssueFormationChange(pilot.player);
		CHECK( Said() == Texts{L"1 ship will assume \"Vic\" formation. A V, two legs angled back behind you."} );
		orders.ai.IssueFormationChange(pilot.player);
		CHECK( Said() == Texts{L"1 ship will no longer fly in formation."} );
	}
}
// #endregion unit tests



} // test namespace
