/* Voice.h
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

#include "../SDL.h"

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <optional>
#include <string>
#include <vector>



// The one exit: what is said goes to NVDA, to speech and to braille the same, and into a log. A text is one line.
//
// Everything waits its turn, and a key stops what is being said. So the answer to a key is heard at once, and what the
// key brought about before the answer came is not cut off by it.
class Voice {
public:
	// What is used of NVDA's own client. That NVDA does not run is what each gives back, and no fault.
	struct Nvda {
		unsigned long (*cancelSpeech)();
		unsigned long (*speakText)(const wchar_t *);
		unsigned long (*brailleMessage)(const wchar_t *);
	};


public:
	// The client that lies among the resources of the game; nothing if it is not there, or not for this system.
	static std::optional<Nvda> Load(const std::filesystem::path &resources);

	// The log is written in this folder.
	void Open(const std::filesystem::path &config);
	// Speak through this from now on. Without it there is only the log.
	void Through(const std::optional<Nvda> &client);
	// Whether NVDA took the last text: then somebody listens.
	bool IsHeard() const;

	// This may be called while the engine calculates, on its thread. The rest is for the main thread. Nothing to say is
	// silence.
	void Say(const std::string &text);
	// To be called every frame: only then what waits is said.
	void Step();
	// A key was pressed, other than the two that follow.
	void Stop();
	// What was said before, from the last thing on; and forward again. Silent at both ends.
	void Back();
	void Forward();

	// This key was pressed on this screen: a line for the log only.
	void Key(SDL_Keycode key, Uint16 mod, const std::string &screen);


private:
	void Again();
	void Silence();
	void Speak(const std::vector<std::string> &texts);
	void Write(const std::string &kind, const std::string &text);


private:
	std::optional<Nvda> nvda;
	bool isHeard = false;

	const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
	std::ofstream log;

	std::mutex waitingMutex;
	std::vector<std::string> waiting;

	std::vector<std::string> said;
	// What was said again last, or the end of it all.
	std::size_t place = 0;

	// What stands on the braille display, and since when.
	std::string shown;
	std::chrono::steady_clock::time_point shownAt;
};
