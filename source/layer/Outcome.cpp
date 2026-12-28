/* Outcome.cpp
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

#include "Outcome.h"

#include <algorithm>

using namespace std;



void Outcome::Press()
{
	before = now;
	wait = 2;
}



void Outcome::Open()
{
	wait = 0;
}



bool Outcome::IsPending() const
{
	return wait;
}



string Outcome::Step(const State &state, bool isAnswered, const Wording::Words &words)
{
	now = state;
	const bool isDone = wait == 1;
	wait = max(wait - 1, 0);
	if(!isDone)
		return {};
	// Whatever else was said of the key, this the game leaves out.
	if(now.course != before.course)
		return now.course;
	if(isAnswered)
		return {};
	if(now == before)
		return words("layer: nothing", {});
	return now.zoom == before.zoom ? string() : words("layer: zoom", {{"<percent>", to_string(now.zoom)}});
}
