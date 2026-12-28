/* Tour.cpp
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

#include "Tour.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <ranges>
#include <tuple>
#include <utility>

using namespace std;

using Place = Trail::Place;

namespace {
	// Whether who is at the one has come to the other as well: anywhere in the system will do if no planet is named.
	bool IsAt(const Place &at, const Place &wanted)
	{
		return at.system == wanted.system && (!wanted.planet || at.planet == wanted.planet);
	}

	void Add(vector<const System *> &systems, const System *system)
	{
		if(ranges::find(systems, system) == systems.end())
			systems.push_back(system);
	}
}



Tour::Tour(vector<Errand> errands, const Place &start, Days days)
	: start(start), days(std::move(days))
{
	for(Errand &errand : errands)
		erase_if(errand.places, [this](const Place &place) {
			const bool isKnown = isfinite(this->days(this->start.system, place.system));
			if(!isKnown)
				Add(unknown, place.system);
			return !isKnown; });
	erase_if(errands, [](const Errand &errand) { return errand.places.empty(); });
	// The most urgent first, or the nearest: neither is always the best.
	ranges::stable_sort(errands, {}, &Errand::deadline);
	Plan plan = Best(errands);
	ranges::stable_sort(errands, {}, [this](const Errand &errand) { return Length({{errand.places.back()}}); });
	if(const Plan nearest = Best(errands); Loss(nearest) < Loss(plan))
		plan = nearest;

	for(const Step &step : plan.order)
		if(!IsAt(places.empty() ? start : places.back(), step.place))
			places.push_back(step.place);
	for(const Errand &errand : plan.dropped)
	{
		// What has no end is not too late: from where the others are no way is known.
		if(errand.deadline == Errand().deadline)
			Add(unknown, errand.places.back().system);
		else
			dropped.push_back(errand.mission);
	}
}



const vector<Place> &Tour::Places() const
{
	return places;
}



const vector<const Mission *> &Tour::Dropped() const
{
	return dropped;
}



const vector<const System *> &Tour::Unknown() const
{
	return unknown;
}



Tour::Plan Tour::Best(vector<Errand> errands) const
{
	Plan plan = Fit(errands);
	for(Plan next = plan; ; plan = next)
	{
		ranges::stable_partition(errands, [&plan](const Errand &errand) {
			return ranges::find(plan.dropped, errand.mission, &Errand::mission) != plan.dropped.end(); });
		next = Fit(errands);
		if(Loss(next) >= Loss(plan))
			return plan;
	}
}



tuple<ptrdiff_t, size_t, double> Tour::Loss(const Plan &plan) const
{
	return {ranges::count(plan.dropped, true, &Errand::isUnique), plan.dropped.size(), Length(plan.order)};
}



Tour::Plan Tour::Fit(const vector<Errand> &errands) const
{
	Plan plan;
	for(const Errand &errand : errands)
	{
		const Order with = With(plan.order, errand);
		if(isfinite(Length(with)))
			plan.order = with;
		else
			plan.dropped.push_back(errand);
	}
	return plan;
}



Tour::Order Tour::With(const Order &order, const Errand &errand) const
{
	const auto Insert = [](Order into, size_t number, const Step &step) {
		into.insert(into.begin() + static_cast<ptrdiff_t>(number), step);
		return into; };
	vector<Order> orders;
	for(size_t last = 0; last <= order.size(); ++last)
	{
		Order with = Insert(order, last, {errand.places.back(), errand.deadline});
		size_t end = last;
		for(const Place &stop : errand.places | views::take(errand.places.size() - 1))
		{
			vector<Order> stopped;
			for(size_t number = 0; number <= end; ++number)
				stopped.push_back(Insert(with, number, {stop}));
			with = Shortest(stopped);
			++end;
		}
		orders.push_back(with);
	}
	return Shortest(orders);
}



double Tour::Length(const Order &order) const
{
	const Place *at = &start;
	double day = 0.;
	for(const Step &step : order)
	{
		if(!IsAt(*at, step.place))
		{
			// A take-off takes a day too.
			day += (at->planet ? 1. : 0.) + days(at->system, step.place.system);
			at = &step.place;
		}
		if(day > step.deadline)
			return numeric_limits<double>::infinity();
	}
	return day;
}



Tour::Order Tour::Shortest(const vector<Order> &orders) const
{
	return *ranges::min_element(orders, {}, [this](const Order &order) { return Length(order); });
}
