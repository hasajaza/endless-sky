/* Bridge.cpp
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

#include "Bridge.h"

#include "BridgeWorld.h"
#include "../Command.h"
#include "../DataFile.h"
#include "../DataNode.h"
#include "../Engine.h"
#include "../GameData.h"
#include "../layer/Layer.h"
#include "../MainPanel.h"
#include "../PlayerInfo.h"
#include "Questions.h"
#include "../UI.h"

#include "../SDL.h"

#include <chrono>
#include <exception>
#include <sstream>
#include <utility>

using namespace std;

namespace {
	// An action the game gets to later than this is refused: whoever asked for it
	// is looking at another situation by now.
	constexpr auto STALE = chrono::seconds(10);
	// Frames between two steps of an action, so that each key has had its effect.
	constexpr int PACE = 5;
}



Bridge::Bridge(PlayerInfo &player, UI &menuPanels, UI &gamePanels)
	: player(player), menuPanels(menuPanels), gamePanels(gamePanels)
{
	if(const char *port = SDL_getenv("ES_BRIDGE"))
	{
		channel = Channel::Open(port);
		// A trial is read from the log; the owner of the machine does not hear it.
		Layer::Get().voice.Through({});
	}
}



void Bridge::Step()
{
	if(!channel)
		return;
	unique_ptr<Channel::Request> request = channel->Take();
	if(!request && !action)
		return;

	// Nothing may be read or changed while the engine is calculating.
	Engine *engine = nullptr;
	if(!gamePanels.IsEmpty())
	{
		engine = &static_cast<MainPanel *>(gamePanels.Root().get())->GetEngine();
		engine->Wait();
	}

	if(request && request->kind == "do")
		Begin(std::move(request));
	else if(request)
		request->answer.set_value(Answer(*request, engine));
	if(action)
		Continue(engine);
}



string Bridge::Answer(const Channel::Request &request, const Engine *engine) const
{
	const size_t space = request.kind.find(' ');
	const string kind = request.kind.substr(0, space);
	if(kind == "alive")
		return "ok "s + (!GameData::IsLoaded() ? "loading" : player.IsLoaded() ? "playing" : "no pilot");
	if(kind == "screen")
		return "ok\n" + Questions::Screen(menuPanels.IsEmpty() ? gamePanels : menuPanels);
	if(kind == "near" && engine)
		return "ok\n" + Questions::Near(player, *engine);
	if(kind == "world" && GameData::IsLoaded())
		return "ok\n" + BridgeWorld::Describe(player);
	if(kind == "value" && space != string::npos)
		return "ok " + to_string(as_const(player).Conditions().Get(request.kind.substr(space + 1)));
	if(kind == "quit")
	{
		SDL_Event event{};
		event.type = SDL_QUIT;
		SDL_PushEvent(&event);
		return "ok";
	}
	return "error: cannot answer " + kind + " now";
}



void Bridge::Begin(unique_ptr<Channel::Request> request)
{
	if(action || chrono::steady_clock::now() - request->arrived > STALE)
	{
		request->answer.set_value(action ? "refused: busy" : "refused: too late");
		return;
	}
	istringstream in(request->body);
	test = Test();
	for(const DataNode &node : DataFile(in))
		test.Load(node, &player.Conditions());
	context = TestContext(&test);
	action = std::move(request);
	pause = 0;
}



void Bridge::Continue(Engine *engine)
{
	if(pause-- > 0)
		return;
	pause = PACE;
	try {
		Command command;
		test.Step(context, player, command);
		if(engine && menuPanels.IsEmpty())
			engine->GiveCommand(command);
		if(context.CurrentTest())
			return;
		// A test that is done closes the game; an action does not.
		SDL_Event event;
		SDL_PeepEvents(&event, 1, SDL_GETEVENT, SDL_QUIT, SDL_QUIT);
		Finish("ok");
	}
	catch(const exception &problem)
	{
		Finish("error: "s + problem.what());
	}
}



void Bridge::Finish(const string &answer)
{
	action->answer.set_value(answer);
	action.reset();
}
