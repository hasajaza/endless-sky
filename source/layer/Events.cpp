/* Events.cpp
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

#include "Events.h"

#include "../Command.h"
#include "../GameData.h"
#include "Keys.h"

using namespace std;



vector<string> Events::Step(bool isPausedNow, bool isFastForwardNow, const Wording::Words &words)
{
	// Until then the sentences are still being read, on another thread.
	if(!GameData::IsLoaded())
		return {};

	vector<string> texts;
	if(isPausedNow != isPaused)
		texts.push_back(words(isPausedNow ? "layer: paused" : "layer: resumed", {}));
	if(isFastForwardNow != isFastForward)
		texts.push_back(words(isFastForwardNow ? "layer: fast forward on" : "layer: fast forward off", {}));
	if(Command::Name() != controls && !Keys::AreAllSet())
		texts.push_back(words("layer: controls", {{"<controls>", Command::Name()}}));
	isPaused = isPausedNow;
	isFastForward = isFastForwardNow;
	controls = Command::Name();
	return texts;
}
