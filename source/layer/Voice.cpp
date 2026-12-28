/* Voice.cpp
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

#include "Voice.h"

#include <iomanip>

using namespace std;

namespace {
	// NVDA takes texts as Windows writes them. What is no UTF-8, in a plugin, becomes a sign that says so; SDL sees
	// that only if there is room for the longest letter behind it.
	wstring Wide(const string &text)
	{
		const string room = text + string(sizeof(char32_t), '\0');
		char *wide = SDL_iconv_string("WCHAR_T", "UTF-8", room.data(), room.size());
		wstring result = reinterpret_cast<const wchar_t *>(wide);
		SDL_free(wide);
		return result;
	}
}



optional<Voice::Nvda> Voice::Load(const filesystem::path &resources)
{
	// By its full path, so that no other file with this name is taken.
	const u8string path = (resources / "nvda" / "nvdaControllerClient.dll").u8string();
	auto *library = SDL_LoadObject(reinterpret_cast<const char *>(path.c_str()));
	if(!library)
		return nullopt;

	const auto Find = [library]<class Function>(Function &function, const char *name) {
		function = reinterpret_cast<Function>(SDL_LoadFunction(library, name));
	};
	Nvda client{};
	Find(client.cancelSpeech, "nvdaController_cancelSpeech");
	Find(client.speakText, "nvdaController_speakText");
	Find(client.brailleMessage, "nvdaController_brailleMessage");
	return client;
}



void Voice::Open(const filesystem::path &config)
{
	log.open(config / "accessibility log.txt");
	log << fixed << setprecision(2);
}



void Voice::Through(const optional<Nvda> &client)
{
	nvda = client;
	isHeard = false;
}



bool Voice::IsHeard() const
{
	return isHeard;
}



void Voice::Say(const string &text)
{
	if(text.empty())
		return;
	const scoped_lock lock(waitingMutex);
	waiting.push_back(text);
}



void Voice::Step()
{
	vector<string> texts;
	{
		const scoped_lock lock(waitingMutex);
		texts.swap(waiting);
	}
	if(texts.empty())
		return;
	Speak(texts);
	// Who is reading back stays where that was, whatever is said meanwhile.
	const bool isReadingBack = place < said.size();
	said.insert(said.end(), texts.begin(), texts.end());
	if(!isReadingBack)
		place = said.size();
}



void Voice::Stop()
{
	// What is still waiting came before the key as well: it is stopped, but not lost.
	Step();
	Silence();
	place = said.size();
}



void Voice::Back()
{
	if(!place)
		return;
	--place;
	Again();
}



void Voice::Forward()
{
	if(place + 1 >= said.size())
		return;
	++place;
	Again();
}



void Voice::Key(SDL_Keycode key, Uint16 mod, const string &screen)
{
	const string control = mod & KMOD_CTRL ? "Control+" : "";
	const string shift = mod & KMOD_SHIFT ? "Shift+" : "";
	const string alt = mod & KMOD_ALT ? "Alt+" : "";
	Write("key", control + shift + alt + SDL_GetKeyName(key) + " on " + screen);
}



void Voice::Again()
{
	Silence();
	Speak({said[place]});
}



void Voice::Silence()
{
	if(nvda)
		nvda->cancelSpeech();
	shown.clear();
}



void Voice::Speak(const vector<string> &texts)
{
	// On the braille display a text replaces the one before it. What stood there for less than half a second nobody has
	// read: that stays, with the new text behind it.
	const auto now = chrono::steady_clock::now();
	if(now - shownAt > chrono::duration<double>(.5))
		shown.clear();
	shownAt = now;

	for(const string &text : texts)
	{
		Write("said", text);
		isHeard = nvda && !nvda->speakText(Wide(text).c_str());
		shown += (shown.empty() ? "" : " ") + text;
	}
	if(nvda)
		nvda->brailleMessage(Wide(shown).c_str());
}



void Voice::Write(const string &kind, const string &text)
{
	const chrono::duration<double> time = chrono::steady_clock::now() - start;
	log << time.count() << " [" << kind << "] " << text << '\n' << flush;
}
