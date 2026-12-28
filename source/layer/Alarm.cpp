/* Alarm.cpp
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

#include "Alarm.h"

#include <algorithm>

using namespace std;



vector<string> Alarm::Step(const vector<Sign> &signs, bool isStill, int patience, int pause,
	const Wording::Words &words)
{
	vector<string> texts;
	const auto Add = [&texts](const string &text) {
		// Two signs can say the same: that the ship is hit, and that less than half is left.
		if(ranges::find(texts, text) == texts.end())
			texts.push_back(text);
	};
	if(!isStill)
	{
		for(auto &[key, it] : known)
			--it.left;
		wait = max(wait - 1, 0);
	}

	string nearest;
	int attackers = 0;
	for(const Sign &sign : signs)
	{
		Known &it = known[{sign.name, sign.id}];
		if(!it.isSaid || !sign.isUrgent)
			it.left = patience;
		it.over = sign.over;
		if(it.isSaid || (sign.isAttack && wait))
			continue;
		it.isSaid = true;
		if(!sign.isAttack)
			Add(sign.text);
		else if(!attackers++)
			nearest = sign.text;
	}
	if(attackers)
	{
		wait = pause;
		Add(words(attackers == 1 ? "layer: attacker" : "layer: attackers", {{"<number>", to_string(attackers)},
			{"<ship>", nearest}}));
	}

	erase_if(known, [&Add, patience](const auto &entry) {
		const Known &it = entry.second;
		const bool isOver = it.left < patience && it.over;
		if(isOver)
			Add(*it.over);
		return isOver || it.left <= 0;
	});
	return texts;
}
