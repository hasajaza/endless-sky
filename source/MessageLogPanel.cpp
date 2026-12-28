/* MessageLogPanel.cpp
Copyright (c) 2023 by TomGoodIdea

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

Endless Sky is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "MessageLogPanel.h"

#include "audio/Audio.h"
#include "Color.h"
#include "Command.h"
#include "DialogPanel.h"
#include "shader/FillShader.h"
#include "text/Font.h"
#include "text/FontSet.h"
#include "GameData.h"
#include "Information.h"
#include "Interface.h"
#include "layer/Layer.h"
#include "Preferences.h"
#include "Screen.h"
#include "image/SpriteSet.h"
#include "UI.h"
#include "text/WrappedText.h"

using namespace std;

namespace {
	constexpr double PAD = 10.;
}



MessageLogPanel::MessageLogPanel()
	: messages(Messages::GetLog()), width(GameData::Interfaces().Get("message log")->GetValue("width"))
{
	Audio::Pause();
	SetInterruptible(false);
}



MessageLogPanel::~MessageLogPanel()
{
	Audio::Resume();
}



void MessageLogPanel::Draw()
{
	// Dim out everything outside this panel.
	DrawBackdrop();

	// Draw the panel.
	const Color &backColor = *GameData::Colors().Get("message log background");
	FillShader::Fill(
		Point(Screen::Left() + .5 * width, 0.),
		Point(width, Screen::Height()),
		backColor);

	Panel::DrawEdgeSprite(SpriteSet::Get("ui/right edge"), Screen::Left() + width);

	Information info;
	if(messages.empty())
		info.SetCondition("empty");
	else
	{
		const Font &font = FontSet::Get(Preferences::GetFontSize());

		// Parameters for drawing messages:
		WrappedText messageLine(font);
		messageLine.SetAlignment(Preferences::GetTextAlignment());
		messageLine.SetWrapWidth(width - 2. * PAD);

		// Draw messages.
		Point pos = Screen::BottomLeft() + Point(PAD, scroll);
		Capture &capture = Layer::Get().capture;
		int count = 0;
		int countNewer = 0;
		double toScroll = 0.;
		for(size_t i = 0; i < messages.size(); ++i)
		{
			if(!IsShown(i))
				continue;

			const auto &[text, category] = messages[i];
			messageLine.Wrap(text);
			pos.Y() -= messageLine.Height();
			++count;
			const bool isSelected = i == selected;
			if(isSelected)
			{
				countNewer = count - 1;
				if(isMoved)
					toScroll = max(0., Screen::Top() + PAD - pos.Y())
						+ min(0., Screen::Bottom() - pos.Y() - messageLine.Height());
				FillShader::Fill(Rectangle::FromCorner(pos - .5 * Point(PAD, PAD),
					Point(width - PAD, messageLine.Height())), *GameData::Colors().Get("faint"));
			}
			// The selected one is drawn before it has come into view as well, for who does not see it.
			if(isSelected || pos.Y() >= Screen::Top() - 3 * font.Height())
			{
				capture.About(isSelected ? "messages" : "other messages");
				capture.Row(isSelected);
				messageLine.Draw(pos, category->LogColor());
			}
		}
		capture.About({});
		capture.List("messages", Rectangle::FromCorner(Screen::TopLeft(), Point(width, Screen::Height())), true,
			{count - countNewer, count});

		maxScroll = max(0., scroll - pos.Y() + Screen::Top());
		scroll += toScroll;
		isMoved = false;
	}

	if(importantOnly)
		info.SetCondition("important messages only");

	GameData::Interfaces().Get("message log")->Draw(info, this);
}



bool MessageLogPanel::KeyDown(SDL_Keycode key, Uint16 mod, const Command &command, bool isNewPress)
{
	if(command.Has(Command::MESSAGE_LOG) || key == 'd' || key == SDLK_ESCAPE
			|| (key == 'w' && (mod & (KMOD_CTRL | KMOD_GUI))))
		GetUI().Pop(this);
	else if(key == SDLK_PAGEUP || key == SDLK_PAGEDOWN)
		Select(key == SDLK_PAGEUP, Until::DAY);
	else if(key == SDLK_HOME || key == SDLK_END)
		Select(key == SDLK_HOME, Until::LAST);
	else if(key == SDLK_UP || key == SDLK_DOWN)
		Select(key == SDLK_UP, Until::NEXT);
	else if(key == 'i')
	{
		importantOnly = !importantOnly;
		// In place of one that is hidden now comes the one before it, or if there is none the one after it.
		for(const bool isOlder : {true, false})
			if(!messages.empty() && !IsShown(selected))
				Select(isOlder, Until::NEXT);
		isMoved = true;
	}
	else if(key == 'c' && !messages.empty())
		GetUI().Push(DialogPanel::CallFunctionIfOk(&Messages::ClearLog, "Clear the message log?", 2));

	return true;
}



bool MessageLogPanel::Drag(double dx, double dy)
{
	scroll = max(0., min(maxScroll, scroll + dy));

	return true;
}



bool MessageLogPanel::Scroll(double dx, double dy)
{
	return Drag(0., dy * Preferences::ScrollSpeed());
}



bool MessageLogPanel::IsShown(size_t index) const
{
	return !importantOnly || messages[index].second->IsImportant();
}



void MessageLogPanel::Select(bool isOlder, Until until)
{
	const Message::Category *day = GameData::MessageCategories().Get("daily");
	// Before the first one comes a number that no message has.
	for(size_t i = selected + (isOlder ? 1 : -1); i < messages.size(); i += (isOlder ? 1 : -1))
		if(IsShown(i))
		{
			selected = i;
			if(until == Until::NEXT || (until == Until::DAY && messages[i].second == day))
				break;
		}
	isMoved = true;
}
