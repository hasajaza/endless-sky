/* Lookout.cpp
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

#include "Lookout.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <numbers>
#include <utility>

using namespace std;

namespace {
	// In the order of the kinds.
	const array KINDS = {"layer: planets", "layer: exits", "layer: enemies", "layer: other ships", "layer: wrecks",
		"layer: asteroids", "layer: boxes", "layer: own ships", "layer: bodies"};
	static_assert(KINDS.size() == static_cast<size_t>(Thing::Kind::BODY) + 1);
	const array DIRECTIONS = {"layer: north", "layer: north-east", "layer: east", "layer: south-east", "layer: south",
		"layer: south-west", "layer: west", "layer: north-west"};

	double Distance(const Thing &thing)
	{
		return hypot(thing.x, thing.y);
	}

	// Two digits that count: more is not seen.
	string Rounded(double distance)
	{
		string digits = to_string(lround(distance));
		if(digits.size() > 2)
			fill(next(digits.begin(), 2), digits.end(), '0');
		return digits;
	}
}



void Lookout::Open()
{
	isNew = true;
}



string Lookout::Go(const vector<Thing> &now, bool isForward, const Wording::Words &words)
{
	if(isNew || ranges::find(now, kind, &Thing::kind) == now.end())
	{
		const string text = Come(now, static_cast<int>(kind), 1, words);
		return text.empty() ? Come(now, 0, 1, words) : text;
	}
	Renew(now);
	const auto here = ranges::find(order, at);
	vector<const void *> ahead(isForward ? next(here) : order.begin(), isForward ? order.end() : here);
	if(!isForward)
		ranges::reverse(ahead);
	// What is gone is skipped.
	const auto found = ranges::find_if(ahead, [this, &now](const void *id) { return Find(now, id); });
	if(found == ahead.end())
		return {};
	at = *found;
	return Text(*Find(now, at), words);
}



string Lookout::Turn(const vector<Thing> &now, bool isForward, const Wording::Words &words)
{
	const int step = isForward ? 1 : -1;
	return Come(now, static_cast<int>(kind) + step, step, words);
}



string Lookout::Follow(const vector<Thing> &now, const void *id, const Wording::Words &words)
{
	const auto it = ranges::find(now, id, &Thing::id);
	if(it == now.end())
		return {};
	if(exchange(isNew, false) || it->kind != kind)
		order.clear();
	kind = it->kind;
	Renew(now);
	at = id;
	return Tell(now, id, words);
}



string Lookout::Tell(const vector<Thing> &now, const void *id, const Wording::Words &words)
{
	const auto it = ranges::find(now, id, &Thing::id);
	if(it == now.end())
		return {};
	// The heading of the kind is not said here.
	Thing thing = *it;
	thing.text = Wording::Together({thing.text, thing.kind == Thing::Kind::ENEMY ? words("layer: enemy", {})
		: thing.kind == Thing::Kind::WRECK ? words("layer: disabled", {})
		: thing.kind == Thing::Kind::OWN ? words("layer: yours", {}) : string()});
	return Text(thing, words);
}



const Thing *Lookout::At(const vector<Thing> &now) const
{
	const auto it = ranges::find(now, at, &Thing::id);
	return isNew || it == now.end() ? nullptr : &*it;
}



string Lookout::Direction(double x, double y, const Wording::Words &words)
{
	// From the north by the east; the game counts down to the south.
	const auto count = static_cast<long>(DIRECTIONS.size());
	const long step = lround(atan2(x, -y) * static_cast<double>(count) / (2. * numbers::pi));
	return words(DIRECTIONS.at(static_cast<size_t>((step + count) % count)), {});
}



string Lookout::Text(const Thing &thing, const Wording::Words &words)
{
	const string direction = thing.x != 0. || thing.y != 0. ? Direction(thing.x, thing.y, words) : string();
	const string place = !thing.hasDistance ? direction : Distance(thing) <= thing.radius ? words("layer: here", {})
		: words("layer: place", {{"<distance>", Rounded(Distance(thing))}, {"<direction>", direction}});
	return Wording::Together({thing.text, place});
}



string Lookout::Come(const vector<Thing> &now, int from, int step, const Wording::Words &words)
{
	for(int i = from; i >= 0 && cmp_less(i, KINDS.size()); i += step)
	{
		const auto wanted = static_cast<Thing::Kind>(i);
		const auto count = ranges::count(now, wanted, &Thing::kind);
		if(!count)
			continue;
		kind = wanted;
		order.clear();
		Renew(now);
		at = order.front();
		isNew = false;
		return Wording::Sentences({Wording::Together({words(KINDS.at(static_cast<size_t>(i)), {}), to_string(count)}),
			Text(*Find(now, at), words)});
	}
	return {};
}



const Thing *Lookout::Find(const vector<Thing> &now, const void *id) const
{
	// An enemy that is disabled now is no longer of its kind.
	const auto it = ranges::find_if(now, [this, id](const Thing &thing) { return thing.id == id && thing.kind == kind; });
	return it == now.end() ? nullptr : &*it;
}



void Lookout::Renew(const vector<Thing> &now)
{
	vector<const Thing *> fresh;
	for(const Thing &thing : now)
		if(thing.kind == kind && ranges::find(order, thing.id) == order.end())
			fresh.push_back(&thing);
	// What is only a direction is further than anything here.
	ranges::sort(fresh, {}, [](const Thing *thing) { return pair(!thing->hasDistance, Distance(*thing)); });
	ranges::transform(fresh, back_inserter(order), &Thing::id);
}
