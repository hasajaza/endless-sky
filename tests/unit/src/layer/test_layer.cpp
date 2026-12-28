/* test_layer.cpp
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
#include "../../../../source/layer/Layer.h"

// ... and any system includes needed for the test file.
#include "../../../../source/Color.h"
#include "../../../../source/Command.h"
#include "controls.h"
#include "../../../../source/Engine.h"
#include "../../../../source/GameData.h"
#include "../../../../source/MenuPanel.h"
#include "../../../../source/Panel.h"
#include "panels.h"
#include "pilot.h"
#include "../../../../source/PlayerInfo.h"
#include "../../../../source/Point.h"
#include "../../../../source/Rectangle.h"
#include "../../../../source/Screen.h"
#include "../../../../source/UI.h"
#include "universe.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace { // test namespace

// #region mock data
// The events of the game: a key goes down, the mouse moves with this button held, and the player comes back from
// another program.
SDL_Event Down(SDL_Keycode key)
{
	SDL_Event event{};
	event.type = SDL_KEYDOWN;
#ifdef ES_USE_SDL3
	event.key.key = key;
#else
	event.key.keysym.sym = key;
#endif
	return event;
}

SDL_Event Moved(Uint32 button)
{
	SDL_Event event{};
	event.type = SDL_MOUSEMOTION;
	event.motion.state = button;
	return event;
}

const SDL_Event RETURNED = [] {
	SDL_Event event{};
#ifdef ES_USE_SDL3
	event.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
#else
	event.type = SDL_WINDOWEVENT;
	event.window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
#endif
	return event;
}();

// What reached NVDA. Its functions are given nothing that could hold this.
std::wstring &Reached()
{
	static std::wstring all;
	return all;
}

std::wstring Taken()
{
	return std::exchange(Reached(), {});
}

unsigned long Cancel()
{
	Reached() += L"stop. ";
	return 0;
}

unsigned long Speak(const wchar_t *text)
{
	Reached() += std::wstring(text) + L". ";
	return 0;
}

unsigned long Braille(const wchar_t * /* text */)
{
	return 0;
}

// What comes of a key on a screen that is not drawn yet, and that it is one of ours or one for the game.
std::wstring Pressed(Layer &layer, SDL_Keycode key, Layer::Place place = Layer::Place::SCREEN, bool isHeld = false)
{
	static const auto SCREEN = std::make_shared<const Kept>();
	UI ui;
	const bool isOurs = layer.Press(key, KMOD_NONE, isHeld, place, SCREEN, ui);
	return (isOurs ? L"ours: " : L"game: ") + Taken();
}

// The same of a key that goes on being held.
std::wstring Held(Layer &layer, SDL_Keycode key, Layer::Place place = Layer::Place::SCREEN)
{
	return Pressed(layer, key, place, true);
}

void Listen(Layer &layer)
{
	LoadControls(SCREEN_READER);
	layer.voice.Through(Voice::Nvda{Cancel, Speak, Braille});
	// What another test left.
	Taken();
}

void Begin(Layer &layer)
{
	Listen(layer);
	for(const char *text : {"one", "two", "three"})
		layer.voice.Say(text);
	layer.voice.Step();
	Taken();
}

// A list with one row that the game explains, or not.
class Explained : public Kept {
public:
	explicit Explained(std::string text, std::vector<std::string> lit = {}) : text(std::move(text)), lit(std::move(lit)) {}
	void Draw() override
	{
		Capture &capture = Layer::Get().capture;
		const Rectangle row(Point(50., 10.), Point(100., 20.));
		capture.Area(row, Color(1.f));
		{
			const auto whole = capture.Text("Jump", Point(5., 2.), Color(1.f));
		}
		if(!row.Contains(UI::GetMouse()) || Hovered().empty() || !row.Contains(Hovered().back()))
			return;
		for(const std::string &ship : lit)
			capture.Lit(ship);
		const auto whole = capture.Explanation(text);
	}


private:
	std::string text;
	std::vector<std::string> lit;
};

// What the game draws while it loads: one text under the other, each in the middle.
void Loading(Layer &layer, const Panel &screen, const std::string &percent)
{
	layer.capture.Begin();
	layer.capture.On(&screen);
	{
		const auto whole = layer.capture.Text("Loading", Point(-25., 160.), Color(1.f));
	}
	const auto whole = layer.capture.Text(percent, Point(-12., 185.), Color(1.f));
}

// Some frames of the game with this screen on top: then what stands there is said.
std::wstring Frames(Layer &layer, const std::shared_ptr<Panel> &screen, bool isWaiting = false)
{
	const PlayerInfo player;
	for(int i = 0; i < 4; ++i)
	{
		layer.Follow(screen, player, isWaiting);
		layer.voice.Step();
	}
	return Taken();
}

// The same, as the game asks for it.
std::wstring Frames(Layer &layer, const UI &ui)
{
	const PlayerInfo player;
	for(int i = 0; i < 4; ++i)
		layer.Step(ui, player, false);
	return Taken();
}

// What comes of a key that the game got on this screen.
std::wstring Passed(Layer &layer, SDL_Keycode key, const std::shared_ptr<Panel> &screen, Uint16 mod = KMOD_NONE)
{
	layer.Passed(key, mod, Layer::Place::SCREEN, screen);
	return Frames(layer, screen);
}

// The layer that the game draws to, with this screen open. What other tests have left to be said is taken away.
Layer &Opened(const std::shared_ptr<Panel> &screen, UI &ui)
{
	Layer &layer = Layer::Get();
	Listen(layer);
	Frames(layer, nullptr);
	ui.Push(screen);
	ui.StepAll();
	ui.DrawAll();
	Frames(layer, screen);
	return layer;
}

// A key on this screen, with what comes of it.
std::wstring Pressed(Layer &layer, SDL_Keycode key, const std::shared_ptr<Panel> &screen, UI &ui)
{
	const bool isOurs = layer.Press(key, KMOD_NONE, false, Layer::Place::SCREEN, screen, ui);
	return (isOurs ? L"ours: " : L"game: ") + Frames(layer, screen);
}
// #endregion mock data



// #region unit tests
TEST_CASE( "The brackets read back and forward, as long as they are held", "[layer]" ) {
	Layer layer;
	Begin(layer);
	CHECK( Pressed(layer, '[') == L"ours: stop. three. " );
	CHECK( Held(layer, '[') == L"ours: stop. two. " );
	CHECK( Pressed(layer, ']') == L"ours: stop. three. " );
	CHECK( Pressed(layer, ']') == L"ours: " );
}

TEST_CASE( "What is typed into a field belongs to the field", "[layer]" ) {
	Layer layer;
	Begin(layer);
	CHECK( Pressed(layer, '[', Layer::Place::FIELD) == L"game: stop. " );
}

TEST_CASE( "Any other key goes to the game, stops what is being said and ends reading back", "[layer]" ) {
	Layer layer;
	Begin(layer);
	Pressed(layer, '[');
	Pressed(layer, '[');
	CHECK( Pressed(layer, SDLK_DOWN) == L"game: stop. " );
	CHECK( Pressed(layer, SDLK_l, Layer::Place::FLIGHT) == L"game: stop. " );
	// The arrows look around there, once the engine waits.
	CHECK( Pressed(layer, SDLK_DOWN, Layer::Place::FLIGHT) == L"ours: stop. " );
	CHECK( Pressed(layer, '[') == L"ours: stop. three. " );
}

TEST_CASE( "In flight the values are ours, and what tells of a place or a value works once", "[layer]" ) {
	using enum Layer::Place;
	Layer layer;
	Begin(layer);
	for(const SDL_Keycode key : {SDLK_SEMICOLON, SDLK_COMMA, SDLK_PERIOD, SDLK_QUOTE})
		CHECK( Pressed(layer, key, FLIGHT) == L"ours: stop. " );
	for(const SDL_Keycode key : {SDLK_SEMICOLON, SDLK_QUOTE})
		CHECK( Held(layer, key, FLIGHT) == L"ours: " );
	CHECK( Held(layer, '.', FLIGHT) == L"ours: stop. " );
}

TEST_CASE( "The values in flight begin anew after a key that steers or fires, but not after Shift", "[layer]" ) {
	World();
	Layer layer;
	Listen(layer);
	Pilot pilot;
	Engine engine(pilot.player);
	const auto space = std::make_shared<const Kept>();
	const auto Fly = [&layer, &pilot, &engine, &space](SDL_Keycode key) {
		UI ui;
		Command show;
		layer.Press(key, KMOD_NONE, false, Layer::Place::FLIGHT, space, ui);
		engine.Step(true);
		layer.Fly(space, engine, pilot.player, show, true);
		layer.voice.Step();
		return Taken();
	};
	Fly(SDLK_LSHIFT);
	CHECK( Fly('.') == L"stop. shields 100%. " );
	for(const SDL_Keycode key : {SDLK_LSHIFT, SDLK_LCTRL, SDLK_LEFTBRACKET})
		Fly(key);
	CHECK( Fly('.') == L"stop. hull 100%. " );
	for(const SDL_Keycode key : {SDLK_w, SDLK_SPACE, SDLK_F12, SDLK_F2})
	{
		Fly('.');
		Fly(key);
		CHECK( Fly('.') == L"stop. shields 100%. " );
	}
}

TEST_CASE( "Nothing is said of a key that steers, but of one that fires or scans in vain", "[layer]" ) {
	World();
	Layer layer;
	Listen(layer);
	Pilot pilot;
	Engine engine(pilot.player);
	const auto space = std::make_shared<const Kept>();
	const auto Passed = [&layer, &pilot, &engine, &space](SDL_Keycode key) {
		Command show;
		layer.Passed(key, KMOD_NONE, Layer::Place::FLIGHT, space);
		for(int i = 0; i < 2; ++i)
		{
			engine.Step(true);
			layer.Fly(space, engine, pilot.player, show, true);
			layer.voice.Step();
		}
		return Taken();
	};
	CHECK( Passed('w').empty() );
	CHECK( Passed(SDLK_SPACE) == L"Your ship has no weapon for that.. " );
	CHECK( Passed('e') == L"No secondary weapon chosen.. " );
	CHECK( Passed('v') == L"No target.. " );
	CHECK( Passed('f') == L"Nothing changes here.. " );
}

TEST_CASE( "Who comes back from another program hears in flight where the ship is", "[layer]" ) {
	World();
	Layer layer;
	Listen(layer);
	Pilot pilot;
	Engine engine(pilot.player);
	const auto space = std::make_shared<Kept>();
	const auto Fly = [&layer, &pilot, &engine, &space] {
		Command show;
		engine.Step(true);
		layer.Fly(space, engine, pilot.player, show, true);
		return Frames(layer, space);
	};
	Fly();
	CHECK( Fly().empty() );
	UI ui;
	CHECK_FALSE( layer.Handle(RETURNED, ui) );
	CHECK( Fly() == L"Here, Republic. " );
}

TEST_CASE( "On a planet what the display tells comes last, in place of what is drawn there", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto screen = std::make_shared<Kept>();
	const auto space = std::make_shared<const Kept>();
	layer.space = space;
	layer.gauges = {{"display: fuel", false, "fuel 100%"}};
	for(const Panel *panel : {static_cast<const Panel *>(space.get()), static_cast<const Panel *>(screen.get())})
	{
		layer.capture.On(panel);
		const auto whole = layer.capture.Text(panel == space.get() ? "4.880M credits" : "It rains.", Point(), Color(1.f));
	}
	Frames(layer, screen);
	CHECK( Pressed(layer, '.', screen, ui) == L"ours: stop. It rains.. " );
	CHECK( Pressed(layer, '.', screen, ui) == L"ours: stop. fuel 100%. " );
	CHECK( Pressed(layer, '.', screen, ui) == L"ours: stop. " );
}

TEST_CASE( "Shift, the volume and a key that is held to steer let speech go on", "[layer]" ) {
	using enum Layer::Place;
	Layer layer;
	Begin(layer);
	CHECK( Pressed(layer, SDLK_LSHIFT) == L"game: " );
	CHECK( Pressed(layer, SDLK_VOLUMEUP) == L"game: " );
	CHECK( Pressed(layer, 'w', FLIGHT) == L"game: stop. " );
	CHECK( Held(layer, 'w', FLIGHT) == L"game: " );
	CHECK( Held(layer, 'w', SCREEN) == L"game: stop. " );
	CHECK( Held(layer, 'w', FIELD) == L"game: stop. " );
}

TEST_CASE( "On a screen of buttons the arrows go through them, and Enter types the key of the last one", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto screen = std::make_shared<Kept>();
	ui.Push(screen);
	ui.StepAll();
	layer.capture.On(screen.get());
	const auto Draw = [&layer](const std::string &label, char key) {
		layer.capture.Button(label, key, true, Rectangle());
	};
	Draw("_Quit", 'q');
	Draw("_Load", 'l');
	CHECK( Frames(layer, screen) == L"Kept. Quit, Q. " );
	CHECK( Pressed(layer, SDLK_DOWN, screen, ui) == L"ours: stop. Load, L. " );
	CHECK( Pressed(layer, SDLK_DOWN, screen, ui) == L"ours: stop. " );
	CHECK( Pressed(layer, ';', screen, ui) == L"ours: stop. Kept. Load, L. Keyboard help, Control F1. " );
	CHECK( Pressed(layer, SDLK_RETURN, screen, ui) == L"ours: stop. Nothing changes here.. " );
	CHECK( screen->Typed() == "l" );
}

TEST_CASE( "A key right after the one that closed a screen is for the screen under it", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto screen = std::make_shared<Kept>();
	const auto over = std::make_shared<Kept>();
	ui.Push(screen);
	ui.StepAll();
	for(const auto &[panel, keys] : {std::pair(screen, "ql"), std::pair(over, "lq")})
	{
		layer.capture.On(panel.get());
		for(const char key : std::string(keys))
			layer.capture.Button(std::string(1, key), key, true, Rectangle());
	}
	Frames(layer, screen);
	Frames(layer, over);
	Pressed(layer, SDLK_DOWN, over, ui);
	// Nothing was told of the screen under it yet, and there the first button is chosen.
	layer.Press(SDLK_RETURN, KMOD_NONE, false, Layer::Place::SCREEN, screen, ui);
	CHECK( screen->Typed() == "q" );
	layer.Press(SDLK_DOWN, KMOD_NONE, false, Layer::Place::SCREEN, screen, ui);
	layer.Press(SDLK_RETURN, KMOD_NONE, false, Layer::Place::SCREEN, screen, ui);
	CHECK( screen->Typed() == "ql" );
}

TEST_CASE( "In a dialog the arrows up and down go through its text, also where something is typed", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto screen = std::make_shared<Dialog>();
	ui.Push(screen);
	ui.StepAll();
	layer.capture.On(screen.get());
	{
		const auto whole = layer.capture.Text("Really?\nThink of it.", Point(0., 0.), Color(1.f));
	}
	layer.capture.Button("OK", '\0', false, Rectangle());
	layer.capture.Button("Cancel", '\0', true, Rectangle(), true);
	// Each paragraph by itself, for the brackets.
	CHECK( Frames(layer, screen) == L"Really?. Think of it.. Cancel. " );
	const Layer::Place place = GENERATE(Layer::Place::SCREEN, Layer::Place::FIELD);
	const std::vector<std::pair<SDL_Keycode, std::wstring>> keys = {{SDLK_DOWN, L"Really?. "},
		{SDLK_DOWN, L"Think of it.. "}, {SDLK_UP, L"Really?. "}, {SDLK_UP, L"Cancel. "}};
	for(const auto &[key, said] : keys)
	{
		CHECK( layer.Press(key, KMOD_NONE, false, place, screen, ui) );
		CHECK( Frames(layer, screen) == L"stop. " + said );
	}
	for(const SDL_Keycode key : {SDLK_LEFT, SDLK_RETURN})
		CHECK_FALSE( layer.Press(key, KMOD_NONE, false, place, screen, ui) );
}

TEST_CASE( "Enter on the chosen button of a dialog that does nothing now says that button", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	const auto screen = std::make_shared<Dialog>();
	layer.capture.On(screen.get());
	layer.capture.Button("OK", '\0', false, Rectangle(), true);
	Frames(layer, screen);
	CHECK( Passed(layer, SDLK_RETURN, screen) == L"OK, unavailable. " );
	CHECK( Passed(layer, SDLK_TAB, screen) == L"Nothing changes here.. " );
}

TEST_CASE( "A key that does nothing says so, but for one that moves or that is for the whole game", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	const auto screen = std::make_shared<Kept>();
	layer.capture.On(screen.get());
	layer.capture.Button("_Hire", 'h', true, Rectangle());
	layer.capture.Button("_Fire", 'f', false, Rectangle());
	Frames(layer, screen);
	CHECK( Passed(layer, 'h', screen) == L"Nothing changes here.. " );
	CHECK( Passed(layer, 'f', screen) == L"Fire, F, unavailable. " );
	CHECK( Passed(layer, SDLK_RETURN, screen) == L"Nothing changes here.. " );
	// Also one that means something in flight: space buys and hires.
	CHECK( Passed(layer, SDLK_SPACE, screen) == L"Nothing changes here.. " );
	for(const SDL_Keycode key : {SDLK_UP, SDLK_END, SDLK_LSHIFT, SDLK_F12})
		CHECK( Passed(layer, key, screen).empty() );
}

TEST_CASE( "Shift finds the button that wants a capital, and any other as well", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	const auto screen = std::make_shared<Kept>();
	layer.capture.On(screen.get());
	layer.capture.Button("__Remove", 'R', false, Rectangle());
	layer.capture.Button("_Delete", 'd', false, Rectangle());
	Frames(layer, screen);
	CHECK( Passed(layer, 'r', screen, KMOD_LSHIFT) == L"Remove, Shift R, unavailable. " );
	CHECK( Passed(layer, 'r', screen) == L"Nothing changes here.. " );
	CHECK( Passed(layer, 'd', screen, KMOD_LSHIFT) == L"Delete, D, unavailable. " );
}

TEST_CASE( "With Control or Alt a key goes to the game, and presses no button", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto screen = std::make_shared<Kept>();
	ui.Push(screen);
	ui.StepAll();
	layer.capture.On(screen.get());
	layer.capture.Button("_Quit", 'q', true, Rectangle());
	Frames(layer, screen);
	for(const Uint16 mod : {KMOD_LALT, KMOD_LCTRL})
		CHECK_FALSE( layer.Press(SDLK_RETURN, mod, false, Layer::Place::SCREEN, screen, ui) );
	CHECK( screen->Typed().empty() );
	Taken();
	CHECK( Passed(layer, SDLK_RETURN, screen, KMOD_LALT).empty() );
	CHECK( layer.Press(SDLK_RETURN, KMOD_LSHIFT, false, Layer::Place::SCREEN, screen, ui) );
	CHECK( screen->Typed() == "q" );
}

TEST_CASE( "Enter on a button that does nothing now says so, as its key does", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto screen = std::make_shared<Kept>();
	ui.Push(screen);
	ui.StepAll();
	layer.capture.On(screen.get());
	layer.capture.Button("_Hire", 'h', true, Rectangle());
	layer.capture.Button("_Fire", 'f', false, Rectangle());
	Frames(layer, screen);
	Pressed(layer, SDLK_DOWN, screen, ui);
	CHECK( Pressed(layer, SDLK_RETURN, screen, ui) == L"ours: stop. Fire, F, unavailable. " );
}

TEST_CASE( "A key that opened a screen does nothing there as long as it is held", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto planet = std::make_shared<const Kept>();
	const auto trading = std::make_shared<const Kept>();
	CHECK_FALSE( layer.Press('b', KMOD_NONE, false, Layer::Place::SCREEN, planet, ui) );
	CHECK_FALSE( layer.Press('b', KMOD_NONE, true, Layer::Place::SCREEN, planet, ui) );
	CHECK( layer.Press('b', KMOD_NONE, true, Layer::Place::SCREEN, trading, ui) );
	CHECK_FALSE( layer.Press('b', KMOD_NONE, false, Layer::Place::SCREEN, trading, ui) );
	CHECK_FALSE( layer.Press('b', KMOD_NONE, true, Layer::Place::SCREEN, trading, ui) );
	// Enter does what it does once, for the next question of a conversation stands on the same screen.
	Taken();
	CHECK_FALSE( layer.Press(SDLK_RETURN, KMOD_NONE, false, Layer::Place::SCREEN, trading, ui) );
	CHECK( Taken() == L"stop. " );
	CHECK( layer.Press(SDLK_RETURN, KMOD_NONE, true, Layer::Place::SCREEN, trading, ui) );
	CHECK( Taken().empty() );
	// So does Space, for it would switch a checkbox on and off; but where it is typed it goes on.
	CHECK_FALSE( layer.Press(SDLK_SPACE, KMOD_NONE, false, Layer::Place::SCREEN, trading, ui) );
	CHECK( layer.Press(SDLK_SPACE, KMOD_NONE, true, Layer::Place::SCREEN, trading, ui) );
	CHECK_FALSE( layer.Press(SDLK_SPACE, KMOD_NONE, true, Layer::Place::FIELD, trading, ui) );
}

TEST_CASE( "Control with the key for help shows the keys, but not where a command waits for its key", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto screen = std::make_shared<Kept>();
	ui.Push(screen);
	ui.StepAll();
	using enum Layer::Place;
	CHECK_FALSE( layer.Press(SDLK_F1, KMOD_NONE, false, SCREEN, screen, ui) );
	ui.SetCaptureAllKeyboardInput(true);
	CHECK_FALSE( layer.Press(SDLK_F1, KMOD_LCTRL, false, FIELD, screen, ui) );
	ui.SetCaptureAllKeyboardInput(false);
	ui.StepAll();
	CHECK( ui.Top() == screen );
	// Also where something is typed, for it is no sign.
	CHECK( layer.Press(SDLK_F1, KMOD_LCTRL, false, FIELD, screen, ui) );
	ui.StepAll();
	CHECK( Layer::NameOf(*ui.Top()) == "DialogPanel" );
	// As long as it is held no second one comes.
	CHECK( layer.Press(SDLK_F1, KMOD_LCTRL, true, SCREEN, ui.Top(), ui) );
	CHECK( ui.Stack().size() == 2 );
}

TEST_CASE( "In flight the keys are shown once the engine waits", "[layer]" ) {
	World();
	Layer layer;
	Listen(layer);
	Pilot pilot;
	Engine engine(pilot.player);
	UI ui;
	const auto space = std::make_shared<Kept>();
	ui.Push(space);
	ui.StepAll();
	CHECK( layer.Press(SDLK_F1, KMOD_LCTRL, false, Layer::Place::FLIGHT, space, ui) );
	ui.StepAll();
	CHECK( ui.Top() == space );
	Command show;
	engine.Step(true);
	layer.Fly(space, engine, pilot.player, show, true);
	ui.StepAll();
	CHECK( Layer::NameOf(*ui.Top()) == "DialogPanel" );
}

TEST_CASE( "Who has no pilot is told once at the main menu how to ask for the keys", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	PlayerInfo player;
	UI space;
	const auto Open = [&layer, &player, &space] {
		const auto menu = std::make_shared<MenuPanel>(player, space);
		layer.capture.On(menu.get());
		layer.capture.Button("_New Pilot", 'n', true, Rectangle());
		return Frames(layer, menu);
	};
	CHECK( Open() == L"Main menu. New Pilot, N. Keyboard help, Control F1. " );
	CHECK( Open() == L"Main menu. New Pilot, N. " );
}

TEST_CASE( "A key of the game knows which value was said last, and says how it sorts by it", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto screen = std::make_shared<Kept>();
	layer.capture.On(screen.get());
	for(const auto &[distance, text] : {std::pair(0., "shields:"), std::pair(60., "40%")})
		const auto whole = layer.capture.Text(text, Point(distance, 0.), Color(1.f));
	Frames(layer, screen);
	CHECK( Pressed(layer, '.', screen, ui) == L"ours: stop. shields: 40%. " );
	CHECK( layer.LastValue() == "shields" );
	layer.Sorted("shields", true);
	CHECK( Frames(layer, screen) == L"Sorted by shields, ascending.. " );
	layer.Sorted("shields", false);
	CHECK( Frames(layer, screen) == L"Sorted by shields, descending.. " );
}

TEST_CASE( "The arrows are for the game where it has a list, also when nothing is chosen in it", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto screen = std::make_shared<Kept>();
	layer.capture.On(screen.get());
	layer.capture.Area(Rectangle(Point(50., 10.), Point(100., 1.)), Color(1.f));
	layer.capture.Button("_Sell All", 'e', true, Rectangle());
	CHECK( Pressed(layer, SDLK_DOWN, screen, ui).starts_with(L"ours: ") );
	{
		const auto whole = layer.capture.Text("[buy]", Point(5., 30.), Color(1.f));
	}
	CHECK( Pressed(layer, SDLK_DOWN, screen, ui).starts_with(L"game: ") );
}

TEST_CASE( "To go aside does nothing to a button, nor does Enter once it is gone", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto screen = std::make_shared<Kept>();
	ui.Push(screen);
	ui.StepAll();
	layer.capture.On(screen.get());
	layer.capture.Button("_Quit", 'q', true, Rectangle());
	Frames(layer, screen);
	CHECK( Pressed(layer, SDLK_RIGHT, screen, ui) == L"game: stop. " );

	layer.capture.Begin();
	layer.capture.On(screen.get());
	layer.capture.Button("_Delete", 'd', true, Rectangle());
	// What has come there is said first.
	CHECK( Pressed(layer, SDLK_RETURN, screen, ui) == L"game: stop. Delete, D. " );
	CHECK( screen->Typed().empty() );
}

TEST_CASE( "To go aside on a bar is a click a step further along it", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto screen = std::make_shared<Kept>();
	ui.Push(screen);
	ui.StepAll();
	// The larger all is drawn, the more points of the mouse go into one of the game.
	Screen::SetZoom(GENERATE( 100, 130, 180 ), true);
	layer.capture.On(screen.get());
	SECTION( "Standing, from below" ) {
		layer.capture.Bar("volume", .52, Rectangle(Point(50., 100.), Point(0., 200.)));
		CHECK( Frames(layer, screen) == L"Kept. Master volume, 52 percent. " );
		CHECK( Pressed(layer, SDLK_RIGHT, screen, ui) == L"ours: stop. " );
		CHECK( screen->Clicked() == Point(50., 80.) );
		CHECK( Pressed(layer, SDLK_LEFT, screen, ui) == L"ours: stop. " );
		CHECK( screen->Clicked() == Point(50., 120.) );
		CHECK( Pressed(layer, SDLK_RETURN, screen, ui) == L"game: stop. " );
	}
	SECTION( "Lying, from the left, and not past its end" ) {
		layer.capture.Bar("volume", .97, Rectangle(Point(150., 70.), Point(200., 0.)));
		Frames(layer, screen);
		Pressed(layer, SDLK_RIGHT, screen, ui);
		CHECK( screen->Clicked() == Point(250., 70.) );
		Pressed(layer, SDLK_LEFT, screen, ui);
		CHECK( screen->Clicked() == Point(230., 70.) );
	}
	Screen::SetZoom(100, true);
}

TEST_CASE( "A list belongs to the game, and says when it waits for a key", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto screen = std::make_shared<Kept>();
	layer.capture.On(screen.get());
	layer.capture.Area(Rectangle(Point(50., 10.), Point(100., 20.)), Color(1.f));
	{
		const auto whole = layer.capture.Text("Jump", Point(5., 2.), Color(1.f));
	}
	layer.capture.Button("_Next", 'n', true, Rectangle());
	CHECK( Frames(layer, screen) == L"Kept. Jump. " );
	CHECK( Pressed(layer, SDLK_DOWN, screen, ui) == L"game: stop. " );
	// Held down it is said once.
	CHECK( Pressed(layer, ';', screen, ui) == L"ours: stop. Kept. Jump. Keyboard help, Control F1. " );
	CHECK( layer.Press(';', KMOD_NONE, true, Layer::Place::SCREEN, screen, ui) );
	CHECK( Frames(layer, screen).empty() );
	CHECK( Frames(layer, screen, true) == L"Jump, waiting for the new one. " );
	CHECK( Frames(layer, screen) == L"Jump. " );
}

TEST_CASE( "The comma and the period go through the values, as long as they are held", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto screen = std::make_shared<Kept>();
	layer.capture.On(screen.get());
	layer.capture.Area(Rectangle(Point(50., 10.), Point(100., 20.)), Color(1.f));
	double x = 5.;
	for(const char *text : {"Jump", "J", "Used twice"})
		const auto whole = layer.capture.Text(text, Point(x += 20., 2.), Color(1.f));
	Frames(layer, screen);
	const std::vector<std::pair<char, std::wstring>> keys = {{',', L""}, {'.', L"J. "}, {'.', L"Used twice. "}, {'.', L""},
		{',', L"J. "}, {',', L"Jump, J, Used twice. "}, {',', L""}};
	for(const auto &[key, said] : keys)
		CHECK( Pressed(layer, key, screen, ui) == L"ours: stop. " + said );
	CHECK( layer.Press('.', KMOD_NONE, true, Layer::Place::SCREEN, screen, ui) );
	CHECK( Frames(layer, screen) == L"stop. J. " );
	CHECK( Pressed(layer, '.', Layer::Place::FIELD) == L"game: stop. " );
}

TEST_CASE( "Quote says what the game explains of what was said, and leaves nothing lit up", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Screen::SetRaw(1000, 800, true);
	Screen::SetZoom(GENERATE( 100, 130 ), true);
	UI ui;
	const auto screen = std::make_shared<Explained>("To _another system\n\nWith a drive.",
		std::vector<std::string>{"Wing", "Wasp One"});
	Layer &layer = Opened(screen, ui);
	// With it comes for which ships it is, as those light up.
	CHECK( Pressed(layer, '\'', screen, ui) == L"ours: stop. To another system. With a drive.. For Wing, Wasp One.. " );
	CHECK( screen->Hovered().front() == Point(6., 3.) );
	CHECK( screen->Hovered().back().X() < Screen::Left() );
	CHECK_FALSE( layer.pointer.At() );
	CHECK( layer.capture.Of(screen.get())->explanation.empty() );
	CHECK( layer.capture.Of(screen.get())->lit.empty() );
	Screen::SetZoom(100, true);
	Screen::SetRaw(0, 0, true);
}

TEST_CASE( "What the game does not explain is silent, and held down quote asks once", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	UI ui;
	const auto screen = std::make_shared<Explained>("");
	Layer &layer = Opened(screen, ui);
	CHECK( Pressed(layer, '\'', screen, ui) == L"ours: stop. " );
	CHECK( layer.Press('\'', KMOD_NONE, true, Layer::Place::SCREEN, screen, ui) );
	// There and away again.
	CHECK( screen->Hovered().size() == 2 );
}

TEST_CASE( "The real mouse does nothing on a screen for who listens, unless it drags", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	UI ui;
	const auto screen = std::make_shared<Kept>();
	ui.Push(screen);
	Layer layer;
	// Without a screen reader it is for the game.
	CHECK_FALSE( layer.Handle(Moved(0), ui) );
	Begin(layer);
	CHECK( layer.Handle(Moved(0), ui) );
	CHECK( layer.Handle(Moved(SDL_BUTTON(3)), ui) );
	CHECK_FALSE( layer.Handle(Moved(SDL_BUTTON(1)), ui) );
	SDL_Event click{};
	click.type = SDL_MOUSEBUTTONDOWN;
	CHECK_FALSE( layer.Handle(click, ui) );
	// In flight it aims and steers.
	layer.space = screen;
	CHECK_FALSE( layer.Handle(Moved(0), ui) );
}

TEST_CASE( "What lies over a screen for the looks is not said and has no keys", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto screen = std::make_shared<Kept>();
	ui.Push(screen);
	ui.Push(std::make_shared<Veil>());
	ui.StepAll();
	layer.capture.On(screen.get());
	layer.capture.Button("_Quit", 'q', true, Rectangle());
	layer.capture.Button("_Load", 'l', true, Rectangle());
	CHECK( Frames(layer, ui) == L"Kept. Quit, Q. " );
	CHECK( layer.Handle(Down(SDLK_DOWN), ui) );
	CHECK( Frames(layer, ui) == L"stop. Load, L. " );
	// One for the game, of which nothing comes.
	CHECK_FALSE( layer.Handle(Down('x'), ui) );
	CHECK( Frames(layer, ui) == L"stop. Nothing changes here.. " );
}

TEST_CASE( "A key is typed in a field, and where the game waits for the new key of a command", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Begin(layer);
	UI ui;
	const auto screen = std::make_shared<Dialog>();
	ui.Push(screen);
	CHECK( layer.Handle(Down('['), ui) );
	screen->acceptsInput = true;
	CHECK_FALSE( layer.Handle(Down('['), ui) );
	screen->acceptsInput = false;
	ui.SetCaptureAllKeyboardInput(true);
	CHECK_FALSE( layer.Handle(Down('['), ui) );
}

TEST_CASE( "A key that only scrolls says nothing of the row that moves with it", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	const auto screen = std::make_shared<Kept>();
	const auto Draw = [&layer, &screen](double y) {
		layer.capture.Begin();
		layer.capture.On(screen.get());
		layer.capture.Area(Rectangle(Point(50., y + 8.), Point(100., 20.)), Color(1.f));
		const auto whole = layer.capture.Text("Jump", Point(5., y), Color(1.f));
	};
	Draw(2.);
	Frames(layer, screen);
	Draw(42.);
	CHECK( Passed(layer, SDLK_PAGEDOWN, screen).empty() );
	Draw(2.);
	CHECK( Passed(layer, SDLK_DOWN, screen) == L"Jump. " );
}

TEST_CASE( "The place in the buttons is kept while another screen lies over them", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto screen = std::make_shared<Kept>();
	auto over = std::make_shared<Kept>();
	for(const auto &it : {screen, over})
	{
		layer.capture.On(it.get());
		layer.capture.Button("_Quit", 'q', true, Rectangle());
		layer.capture.Button("_Load", 'l', true, Rectangle());
	}
	Frames(layer, screen);
	CHECK( Pressed(layer, SDLK_DOWN, screen, ui) == L"ours: stop. Load, L. " );
	CHECK( Frames(layer, over) == L"Kept. Quit, Q. " );
	over.reset();
	CHECK( Frames(layer, screen) == L"Kept. Load, L. " );
	// Who comes back from another program hears it as well.
	layer.Handle(RETURNED, ui);
	CHECK( Frames(layer, screen) == L"Kept. Load, L. " );
}

TEST_CASE( "A sign that the game fills in as a key gets its name in every text", "[layer]" ) {
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Load(universe, NAMES);
	Layer layer;
	Listen(layer);
	layer.Say("Press \"[\" to go back.");
	CHECK( Frames(layer, nullptr) == L"Press \"left bracket\" to go back.. " );
}

TEST_CASE( "While the game loads, how far it is runs on in silence, and the semicolon says it", "[layer]" ) {
	// There are no words of ours yet.
	static UniverseObjects universe;
	GameData::SetUniverse(universe);
	Layer layer;
	Listen(layer);
	UI ui;
	const auto screen = std::make_shared<Kept>();
	Loading(layer, *screen, "0%");
	CHECK( Frames(layer, screen) == L"Loading. " );
	for(const char *percent : {"1%", "2%", "3%", "4%"})
	{
		Loading(layer, *screen, percent);
		CHECK( Frames(layer, screen).empty() );
	}
	// Again and again, also when it stands still.
	const std::vector<std::pair<char, std::wstring>> keys = {{';', L"Loading. 4%. "}, {';', L"Loading. 4%. "},
		{'.', L"Loading. "}, {'.', L"4%. "}};
	for(const auto &[key, said] : keys)
		CHECK( Pressed(layer, key, screen, ui) == L"ours: stop. " + said );
}
// #endregion unit tests



} // test namespace
