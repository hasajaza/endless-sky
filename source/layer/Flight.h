/* Flight.h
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

#pragma once

#include "Alarm.h"
#include "../Command.h"
#include "Lookout.h"
#include "Outcome.h"
#include "Reader.h"
#include "Thing.h"
#include "Wording.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

class Engine;
class Minable;
class Outfit;
class PlayerInfo;
class System;



// The keys in flight: ours do what they ask, and of those of the game is said what they choose, or that nothing comes
// of them. A key of ours works once the engine waits, for only then can be read what is there.
class Flight {
public:
	void Press(const Command &command);
	// Any other key was pressed: the values begin with the first again, so that the same keys always say the same ones.
	void Begin();
	// The game got a key, for this command if it has one. Not one that steers.
	void Passed(const Command &command);
	// Another screen has the keys now, or space has them again.
	void Open(bool isInSpace);
	// The player has died in space.
	bool IsDead() const;
	// Nobody is there to go on after a pause: in the tests of the game.
	void NeverPause();
	// To be called every frame while the engine waits, also when another screen lies over space. What there is to say;
	// whether something else was said since the last key; and what the game is to show next, for Enter on a friend.
	std::vector<std::string> Step(Engine &engine, PlayerInfo &player, Command &show, bool isOnTop, bool isAnswered,
		const Wording::Words &words);


private:
	// What comes of the keys, as long as no other screen has them.
	std::vector<std::string> Answers(const Command &command, Engine &engine, PlayerInfo &player, Command &show,
		bool isAnswered, const Wording::Words &words);
	// What the game only shows, and is new.
	std::vector<std::string> Alarms(Engine &engine, const PlayerInfo &player, bool isOnTop, const Wording::Words &words);
	static Outcome::State Now(Engine &engine, const PlayerInfo &player, const Wording::Words &words);
	// Do what this command asks: say where the ship is, look around, go there, or go through the values.
	std::string Follow(const Command &command, Engine &engine, PlayerInfo &player, Command &show,
		const Wording::Words &words);
	// One of the values of the target, the ship of the player and where they are, or what the game explains of it.
	std::string Value(const Command &command, const std::vector<Thing> &things, const Engine &engine,
		const PlayerInfo &player, const Wording::Words &words);
	// Choose the secondary weapon whose value was said last beside the others, or no longer.
	void Arm(const Engine &engine, PlayerInfo &player) const;
	// The secondary weapons that a key has chosen, and one of which the ammunition is gone.
	std::string Armed(const Engine &engine, const PlayerInfo &player, const Wording::Words &words);
	// Who gets the orders to the fleet, if that is another than before.
	std::string Ordered(const PlayerInfo &player, const Wording::Words &words);
	// What is chosen now and was not before.
	std::vector<std::string> Chosen(Engine &engine, const PlayerInfo &player, const Wording::Words &words);


private:
	Lookout lookout;
	// The place in the values.
	Reader reader;
	Outcome outcome;
	Alarm alarm;
	bool isDead = false;
	bool canPause = true;
	// The player comes back from another screen, and the system is still the same.
	bool isBack = false;
	// The key that was pressed since the engine waited last, and where the ship was then and what it had chosen.
	Command pressed;
	const System *system = nullptr;
	std::vector<const void *> chosen;
	// The asteroid that the ship is after. Nothing but breaking takes it away.
	std::weak_ptr<const Minable> asteroid;
	bool isMining = false;
	// The ships that get the orders to the fleet, or nothing if all of them do.
	std::vector<const void *> ordered;
	// The secondary weapons that are chosen, with their ammunition.
	std::map<const Outfit *, int> armed;
	// A ship is chosen no longer, and nothing in its place. That is said a frame later, for at boarding a screen opens.
	bool isLost = false;
};
