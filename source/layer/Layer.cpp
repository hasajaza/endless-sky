/* Layer.cpp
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

#include "Layer.h"

#include "../DialogPanel.h"
#include "../Engine.h"
#include "../GameData.h"
#include "Gauges.h"
#include "Help.h"
#include "../Interface.h"
#include "Keys.h"
#include "../Message.h"
#include "../Panel.h"
#include "Picture.h"
#include "../PlayerInfo.h"
#include "../Point.h"
#include "Read.h"
#include "../Ship.h"
#include "../image/Sprite.h"
#include "../UI.h"
#include "Wording.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iterator>
#include <map>
#include <optional>
#include <ranges>
#include <typeinfo>
#include <utility>

using namespace std;

namespace {
	// From data/_ui/layer.txt, or nothing. Until everything is loaded another thread is still reading it.
	const Message *Find(const string &name)
	{
		return GameData::IsLoaded() ? GameData::Messages().Find(name) : nullptr;
	}

	// The model of a ship, by the name of its picture.
	string ModelOf(const string &picture)
	{
		for(const auto &[name, ship] : GameData::Ships())
			if(ship.GetSprite() && ship.GetSprite()->Name() == picture)
				return ship.DisplayModelName();
		return {};
	}

	// Whether the player comes back from another program.
	bool IsReturn(const SDL_Event &event)
	{
#ifdef ES_USE_SDL3
		return event.type == SDL_EVENT_WINDOW_FOCUS_GAINED;
#else
		return event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED;
#endif
	}

	void Type(UI &ui, SDL_Keycode key)
	{
		SDL_Event event{};
		event.type = SDL_KEYDOWN;
#ifdef ES_USE_SDL3
		event.key.key = key;
#else
		event.key.keysym.sym = key;
#endif
		ui.Handle(event);
	}

	// Fill a bar one step more or less, by a click where it then ends. A lying bar fills from the left, a standing one
	// from below.
	void Fill(UI &ui, const Read::Thing &bar, bool isMore)
	{
		const double step = GameData::Interfaces().Get("layer")->GetValue("bar step");
		const double value = clamp((round(bar.value / step) + (isMore ? 1. : -1.)) * step, 0., 1.);
		Pointer::Click(Point(bar.place.x + value * bar.place.width, bar.place.y + (1. - value) * bar.place.height), ui);
	}
}



Layer &Layer::Get()
{
	static Layer layer;
	return layer;
}



string Layer::NameOf(const Panel &panel)
{
	// One compiler writes "class MenuPanel", another "9MenuPanel".
	const string name = typeid(panel).name();
	const auto isLetter = [](unsigned char c) { return isalpha(c); };
	return {ranges::find_if_not(name | views::reverse, isLetter).base(), name.end()};
}



shared_ptr<const Panel> Layer::ScreenOf(const UI &ui)
{
	const auto fromTop = ui.Stack() | views::reverse;
	const auto it = ranges::find_if(fromTop, [](const shared_ptr<Panel> &panel) {
		return Find("screen: " + NameOf(*panel)); });
	return it == fromTop.end() ? ui.Top() : *it;
}



string Layer::Words(const string &name, map<string, string> places)
{
	if(const auto it = places.find("<shown>"); it != places.end())
	{
		it->second = ModelOf(it->second);
		if(it->second.empty())
			return {};
	}
	const Message *message = Find(name);
	return message ? message->Text(places) : string();
}



bool Layer::Handle(const SDL_Event &event, UI &ui)
{
	// Then the screen is said as if it opened.
	if(IsReturn(event))
	{
		screen.reset();
		flight.Open(false);
	}
	const shared_ptr<const Panel> panel = ScreenOf(ui);
	const bool isInSpace = panel == space.lock();
	if(event.type == SDL_MOUSEBUTTONDOWN)
		pressedOn = panel;
	// For who listens the real mouse does nothing on a screen unless it drags, for there it would light up another row, or
	// have a key work on it. In flight it does nothing of the kind.
	if(event.type == SDL_MOUSEMOTION)
		return voice.IsHeard() && !isInSpace && !(event.motion.state & SDL_BUTTON(1));
	if(event.type != SDL_KEYDOWN)
		return false;

#ifdef ES_USE_SDL3
	const SDL_Keycode key = event.key.key;
	const Uint16 mod = event.key.mod;
#else
	const SDL_Keycode key = event.key.keysym.sym;
	const Uint16 mod = event.key.keysym.mod;
#endif
	const bool isHeld = event.key.repeat;
	if(!isHeld)
		voice.Key(key, mod, NameOf(*panel));
	const bool isTyped = ui.CaptureAllKeyboardInput() || panel->AcceptsInput();
	const Place place = isTyped ? Place::FIELD : isInSpace ? Place::FLIGHT : Place::SCREEN;
	if(Press(key, mod, isHeld, place, panel, ui))
		return true;
	if(place != Place::FLIGHT || !isHeld)
		Passed(key, mod, place, panel);
	return false;
}



void Layer::Step(const UI &ui, const PlayerInfo &player, bool isFastForward)
{
	for(const string &text : events.Step(isPaused, isFastForward, Words))
		Say(text);
	Follow(ScreenOf(ui), player, ui.CaptureAllKeyboardInput());
	voice.Step();
}



void Layer::Fly(const shared_ptr<const Panel> &space, Engine &engine, PlayerInfo &player, Command &show, bool isOnTop)
{
	this->space = space;
	gauges = player.GetPlanet() ? Gauges::Look(engine.Display(), engine.Weapons(), player, Words)
		: vector<Read::Value>();
	for(const string &text : flight.Step(engine, player, show, isOnTop, isAnswered, Words))
		Say(text);
	if(UI *ui = exchange(asked, nullptr))
		ShowKeys(space.get(), nullopt, *ui);
	isPaused = engine.IsPaused();
}



bool Layer::Press(SDL_Keycode key, Uint16 mod, bool isHeld, Place place, const shared_ptr<const Panel> &panel, UI &ui)
{
	const bool isUse = place == Place::SCREEN ? Keys::IsUse(key, mod) : Keys::WayOf(key, mod) == Keys::Way::ENTER;
	if(isHeld && (panel != pressedOn.lock() || isUse))
		return true;
	pressedOn = panel;
	// The key before this one can have changed the route in the same frame.
	if(Course *map = MapOf(panel.get()))
		map->Follow(Words);
	const optional<Read> now = place != Place::FLIGHT ? Now(panel.get()) : nullopt;
	if(Keys::IsHelp(key, mod) && AskKeys(place, panel.get(), now, ui))
		return true;
	const Command command = place == Place::FIELD ? Command() : Keys::Ours(key, mod, place == Place::FLIGHT);
	const bool isOfScreen = command && !command.Has(Command::READ_BACK | Command::READ_FORWARD);
	if(isOfScreen && place == Place::FLIGHT)
	{
		Look(command, mod, isHeld);
		return true;
	}
	if(!command || (isOfScreen && !now))
	{
		Interrupt(key, isHeld, place);
		return now && Walk(key, mod, *now, panel, ui);
	}

	if(command.Has(Command::READ_BACK))
		voice.Back();
	else if(command.Has(Command::READ_FORWARD))
		voice.Forward();
	else if(now && (!isHeld || !command.Has(Command::WHERE | Command::EXPLAIN)))
	{
		voice.Stop();
		Answer(command, *now, panel, ui);
	}
	return true;
}



void Layer::Interrupt(SDL_Keycode key, bool isHeld, Place place)
{
	// Steering may not silence every warning.
	if(Keys::IsAside(key) || (isHeld && place == Place::FLIGHT))
		return;
	voice.Stop();
	flight.Begin();
}



void Layer::Look(const Command &command, Uint16 mod, bool isHeld)
{
	// These work once, however long they are held.
	if(isHeld && command.Has(Command::GO_THERE | Command::EXPLAIN | Command::WHERE | Command::SELECT))
		return;
	voice.Stop();
	isAnswered = false;
	flight.Press(mod & KMOD_SHIFT ? command | Command::SHIFT : command);
}



bool Layer::Walk(SDL_Keycode key, Uint16 mod, const Read &now, const shared_ptr<const Panel> &panel, UI &ui)
{
	const Keys::Way way = Keys::WayOf(key, mod);
	if(way == Keys::Way::NONE || now.isList)
		return false;

	Reader &reader = readers[panel];
	const Read::Thing *thing = reader.At(now);
	const bool isForward = way == Keys::Way::DOWN;
	if(isForward || way == Keys::Way::UP)
		Say(now.Things().empty() ? reader.Value(now, isForward) : reader.Go(now, isForward));
	else if(thing && way == Keys::Way::ENTER && thing->key)
	{
		Passed(thing->key, KMOD_NONE, Place::SCREEN, panel);
		Type(ui, thing->key);
	}
	else if(thing && way != Keys::Way::ENTER && !now.bars.empty())
		Fill(ui, *thing, way == Keys::Way::RIGHT);
	else
		return false;
	return true;
}



void Layer::Passed(SDL_Keycode key, Uint16 mod, Place place, const shared_ptr<const Panel> &panel)
{
	if(place == Place::FLIGHT)
	{
		if(Keys::IsAside(key) || Keys::IsOfGame(key, mod) || Keys::IsSteering(key))
			return;
		isAnswered = false;
		flight.Passed(Command(key));
		return;
	}
	const optional<Read> now = Now(panel.get());
	if(!now || Keys::IsAside(key))
		return;
	isAnswered = false;
	if(Keys::IsMovement(key))
	{
		readers[panel].Move(Keys::WayOf(key, KMOD_NONE) != Keys::Way::NONE);
		return;
	}
	const string nothing = Keys::IsOfGame(key, mod) ? string() : Words("layer: nothing", {});
	// In a dialog this is for the button that is chosen.
	if(Keys::IsUse(key, mod) && !now->button.empty())
	{
		readers[panel].Ask(now->button);
		return;
	}
	// Shift is only for a button that wants it.
	auto it = ranges::find(now->buttons, Keys::Typed(key, mod), &Read::Thing::key);
	if(it == now->buttons.end())
		it = ranges::find(now->buttons, key, &Read::Thing::key);
	readers[panel].Ask(it == now->buttons.end() || it->isActive ? nothing : it->text);
}



void Layer::Follow(const shared_ptr<const Panel> &panel, const PlayerInfo &player, bool isWaiting)
{
	// What is in space Flight tells.
	const bool isRead = panel != space.lock();
	if(Course *map = MapOf(panel.get()))
		map->Follow(Words);
	if(panel != screen.lock())
	{
		screen = panel;
		flight.Open(!isRead);
		erase_if(readers, [](const auto &it) { return it.first.expired(); });
		// A planet is called by its name.
		map<string, string> places;
		if(player.GetPlanet())
			player.AddPlayerSubstitutions(places);
		readers[screen].Open(isRead ? Words("screen: " + NameOf(*panel), places) : string());
	}
	if(optional<Read> now = isRead ? Now(panel.get()) : nullopt)
	{
		if(isWaiting)
			now->AddToRow(Words("layer: waiting", {}));
		const string news = readers[screen].Step(*now, isAnswered);
		Say(news);
		// Who plays for the first time cannot know where the keys are told.
		if(!news.empty() && !player.IsLoaded() && NameOf(*panel) == "MenuPanel" && !exchange(hasToldHelp, true))
			Say(Help::Ways("MenuPanel", Words));
	}
}



bool Layer::OnMap(SDL_Keycode key, Uint16 mod, const Panel &map)
{
	// Why no route goes to the chosen system the game writes over the map. A key can come before it is drawn.
	const Picture *picture = capture.Of(&map);
	const vector<Picture::Text> texts = picture ? picture->texts : vector<Picture::Text>();
	const auto refusal = ranges::find(texts, optional<string>("map route error text"), &Picture::Text::color);
	const string why = refusal == texts.end() ? string() : refusal->text;
	// Two keys can come in one frame, and with the first the player may have come back to a map that was under another.
	Course *course = MapOf(&map);
	const optional<string> text = course ? course->Press(key, mod, why, Words) : nullopt;
	Say(text.value_or(string()));
	return text.has_value();
}



void Layer::Do(Chart::Use use)
{
	// Without a value that was said the order is by the one that the map is coloured by, and that stays from then on. A
	// planet has no such value.
	Reader &reader = readers[pressedOn];
	const optional<Read> now = Now(pressedOn.lock().get());
	if(use == Chart::Use::ORDER && !reader.Staying() && now && !now->first.empty())
		reader.Value(*now, true);
	Say(chart.Do(use, LastValue(), Words));
}



void Layer::Do(Market::Use use)
{
	Say(market.Do(use, Words));
}



void Layer::OrderJobs()
{
	board.Reorder(LastValue());
}



string Layer::LastValue() const
{
	const auto it = readers.find(pressedOn);
	return it == readers.end() || !it->second.Staying() ? string() : it->second.Staying()->name;
}



void Layer::Sorted(const string &value, bool isLeastFirst)
{
	Say(Words(isLeastFirst ? "layer: sorted" : "layer: sorted back", {{"<value>", value}}));
	// The chosen row can stand elsewhere now.
	readers[pressedOn].Move(false);
}



void Layer::Say(const string &text)
{
	if(!text.empty())
		isAnswered = true;
	for(const string &paragraph : Wording::Paragraphs(text))
		voice.Say(Wording::Named(paragraph, Words));
}



bool Layer::AskKeys(Place place, const Panel *panel, const optional<Read> &now, UI &ui)
{
	// Where a command waits for a new key this can be that one; and to the dead one key is left, which every other says.
	if(!GameData::IsLoaded() || ui.CaptureAllKeyboardInput() || (place == Place::FLIGHT && flight.IsDead()))
		return false;
	voice.Stop();
	if(place == Place::FLIGHT)
		asked = &ui;
	else
		ShowKeys(panel, now, ui);
	return true;
}



void Layer::ShowKeys(const Panel *panel, const optional<Read> &now, UI &ui) const
{
	vector<string> screens;
	const auto IsAbove = [panel](const shared_ptr<Panel> &it) { return it.get() != panel; };
	for(const shared_ptr<Panel> &it : ui.Stack() | views::reverse | views::drop_while(IsAbove))
	{
		screens.push_back(NameOf(*it));
		if(it->TrapAllEvents())
			break;
	}
	// From the menu itself no key leads to it.
	if(ui.Root() == space.lock() && ui.Top()->IsInterruptible())
		screens.emplace_back("menu");
	ui.Push(DialogPanel::Info(Help::Keys(screens, now ? &*now : nullptr, Words)));
}



Course *Layer::MapOf(const Panel *panel)
{
	const vector<Course *> maps = {&chart, &market, &board};
	const auto it = ranges::find_if(maps, [panel](const Course *map) { return map->IsOn(panel); });
	return it == maps.end() ? nullptr : *it;
}



optional<Read> Layer::Now(const Panel *panel)
{
	const Picture *picture = capture.Of(panel);
	if(!picture)
		return nullopt;
	if(const Course *map = MapOf(panel))
		return map->Tell(*picture, Words);
	// Beside a planet the display stands, and that is said in the same words as in flight.
	vector<const Picture *> under = capture.Under(panel);
	const bool hasDisplay = erase(under, capture.Of(space.lock().get()));
	optional<Read> now(in_place, *picture, Words, under);
	if(hasDisplay)
		now->Insert(now->values.end(), gauges);
	return now;
}



void Layer::Answer(const Command &command, const Read &now, const shared_ptr<const Panel> &panel, UI &ui)
{
	Reader &reader = readers[panel];
	const Course *map = MapOf(panel.get());
	if(command.Has(Command::WHERE))
		Say(Wording::Sentences({reader.Where(now), Help::Ways(NameOf(*panel), Words)}));
	else if(command.Has(Command::PREVIOUS_VALUE | Command::NEXT_VALUE))
	{
		Say(reader.Value(now, command.Has(Command::NEXT_VALUE)));
		if(map == &chart && reader.Staying())
			chart.Color(reader.Staying()->name);
	}
	// What is said of a place on a map is drawn nowhere.
	else if(const Picture::Place *spot = !map || map->IsDrawn() ? reader.Place(now) : nullptr)
	{
		const Picture shown = pointer.Explain(*spot, reader.IsBehind(), *panel, capture, ui);
		Say(Wording::Plain(shown.explanation));
		if(!shown.lit.empty())
			Say(Words("layer: works on", {{"<names>", Wording::Together(shown.lit)}}));
	}
	else
		Say(Wording::Plain(reader.Explanation(now)));
}
