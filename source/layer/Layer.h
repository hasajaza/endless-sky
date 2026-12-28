/* Layer.h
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

#include "Board.h"
#include "Capture.h"
#include "Chart.h"
#include "../Command.h"
#include "Course.h"
#include "Events.h"
#include "Flight.h"
#include "Market.h"
#include "Pointer.h"
#include "Read.h"
#include "Reader.h"
#include "Voice.h"

#include "../SDL.h"

#include <atomic>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class Engine;
class Panel;
class PlayerInfo;
class UI;



// The one object that holds the parts of the layer, each with its own state.
//
// The functions with which the game draws belong to no object and are given nothing to pass on. So they can only reach
// what belongs to nobody either: that is this object, and nothing else of ours.
class Layer {
public:
	// Where a key is pressed: in a field it is typed, in flight it may be held to steer.
	enum class Place {
		SCREEN,
		FIELD,
		FLIGHT
	};


public:
	static Layer &Get();
	// The class of a panel, such as MenuPanel.
	static std::string NameOf(const Panel &panel);
	// The screen that the player is on. What the data file has no name for lies over it for the looks, such as the circle
	// that shrinks over the main menu; but until the data is loaded nothing has a name.
	static std::shared_ptr<const Panel> ScreenOf(const UI &ui);
	// From data/_ui/layer.txt, with these places filled in; nothing if it has no such words.
	static std::string Words(const std::string &name, std::map<std::string, std::string> places);

	// To be called for every event, before the panels get it. Whether it was for the layer: then they do not.
	bool Handle(const SDL_Event &event, UI &ui);
	// To be called every frame, once the panels have been stepped.
	void Step(const UI &ui, const PlayerInfo &player, bool isFastForward);
	// To be called every frame while the engine waits, also when another screen lies over space. The game is to show next
	// what is put in show.
	void Fly(const std::shared_ptr<const Panel> &space, Engine &engine, PlayerInfo &player, Command &show, bool isOnTop);

	// A key was pressed on this screen, or goes on being held; what it does in a list of ours is done to all panels.
	// Whether it was for the layer.
	bool Press(SDL_Keycode key, Uint16 mod, bool isHeld, Place place, const std::shared_ptr<const Panel> &panel, UI &ui);
	// The game got this key on this screen: say what comes of it, or that nothing does. But one that only moves is silent
	// where it can go no further, and one that steers.
	void Passed(SDL_Keycode key, Uint16 mod, Place place, const std::shared_ptr<const Panel> &panel);
	// Say what is new on this screen. It may be waiting for a key that it takes over.
	void Follow(const std::shared_ptr<const Panel> &panel, const PlayerInfo &player, bool isWaiting);
	// A key that the game gives to this map. Whether it was for the layer: then the map does nothing with it.
	bool OnMap(SDL_Keycode key, Uint16 mod, const Panel &map);
	// A button of the map was pressed that is ours.
	void Do(Chart::Use use);
	void Do(Market::Use use);
	void OrderJobs();

	// The name of the value that was said last on this screen, for a key of the game that works on it; or nothing.
	std::string LastValue() const;
	// Such a key has put the list of the game in the order of these values, the least first or the most.
	void Sorted(const std::string &value, bool isLeastFirst);

	// Say this once it is its turn. It may be called on any thread.
	void Say(const std::string &text);


private:
	// A key that is none of ours, or does nothing here: it stops what is being said, and the values in flight begin anew.
	void Interrupt(SDL_Keycode key, bool isHeld, Place place);
	// A key of ours in flight.
	void Look(const Command &command, Uint16 mod, bool isHeld);
	// A key on a screen where the game has no list: it goes through the bars or the buttons, and uses them. In a dialog
	// and where something is typed the arrows up and down go through the values.
	bool Walk(SDL_Keycode key, Uint16 mod, const Read &now, const std::shared_ptr<const Panel> &panel, UI &ui);
	// The player asks which keys do something now. Whether that can be: then they are shown, in flight a little later.
	bool AskKeys(Place place, const Panel *panel, const std::optional<Read> &now, UI &ui);
	// Show which keys do something now, on this screen and on those that a key goes on to; this stands on it.
	void ShowKeys(const Panel *panel, const std::optional<Read> &now, UI &ui) const;
	// The keys of the map that this screen is, or nothing.
	Course *MapOf(const Panel *panel);
	// What stands on this screen, or nothing if it was not drawn.
	std::optional<Read> Now(const Panel *panel);
	// Say what this command of ours asks of the screen.
	void Answer(const Command &command, const Read &now, const std::shared_ptr<const Panel> &panel, UI &ui);


public:
	Board board;
	Capture capture;
	Chart chart;
	Events events;
	Flight flight;
	Market market;
	Pointer pointer;
	Voice voice;
	// Each keeps the place of the player on its screen, for the time that another one lies over it.
	std::map<std::weak_ptr<const Panel>, Reader, std::owner_less<>> readers;
	// The one that was told last.
	std::weak_ptr<const Panel> screen;
	// The one with space on it, what its display tells on a planet, and whether time stands still there.
	std::weak_ptr<const Panel> space;
	std::vector<Read::Value> gauges;
	bool isPaused = false;
	// Where the last key or button of the mouse went down. A key held on another screen does nothing: what it opened, it
	// would also use. So it is with Enter everywhere, for a conversation goes on to the next question on the same screen;
	// and with Space, but where it is typed or fires.
	std::weak_ptr<const Panel> pressedOn;
	// Who is to show which keys do something in flight, once the engine waits.
	UI *asked = nullptr;
	// Whether who has no pilot yet was told how to ask for the keys.
	bool hasToldHelp = false;
	// Whether something was said since the game got a key.
	std::atomic<bool> isAnswered = false;
};
