/* Tour.h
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

#include "Trail.h"

#include <cstddef>
#include <functional>
#include <limits>
#include <tuple>
#include <vector>

class Mission;
class System;



// The route past all missions: each comes in it where that takes the fewest days, and only if none is too late by that.
// It knows the places only by what the game has for them.
class Tour {
public:
	struct Errand {
		const Mission *mission = nullptr;
		// Where the player has to come: to the last of these after the others.
		std::vector<Trail::Place> places;
		// The game offers it only once, so the others give way to it.
		bool isUnique = false;
		// In how many days it has to be done, if there is an end to that.
		double deadline = std::numeric_limits<double>::max();
	};

	// How many days it is from the one to the other; without end where no way is known.
	using Days = std::function<double(const System *, const System *)>;


public:
	Tour(std::vector<Errand> errands, const Trail::Place &start, Days days);

	// Where it goes, one after the other; what there is no time for on it; and to where no way is known.
	const std::vector<Trail::Place> &Places() const;
	const std::vector<const Mission *> &Dropped() const;
	const std::vector<const System *> &Unknown() const;


private:
	struct Step {
		Trail::Place place;
		double deadline = std::numeric_limits<double>::max();
	};

	using Order = std::vector<Step>;

	struct Plan {
		Order order;
		std::vector<Errand> dropped;
	};


private:
	// What finds no place in this order gets one before the others, as long as that helps.
	Plan Best(std::vector<Errand> errands) const;
	// How bad a plan is: by what it drops, and then by how many days it takes.
	std::tuple<std::ptrdiff_t, std::size_t, double> Loss(const Plan &plan) const;
	// Each of them gets its place after those before it, if there still is one.
	Plan Fit(const std::vector<Errand> &errands) const;
	Order With(const Order &order, const Errand &errand) const;
	// How many days it takes; without end if one of them comes too late.
	double Length(const Order &order) const;
	Order Shortest(const std::vector<Order> &orders) const;


private:
	Trail::Place start;
	Days days;

	std::vector<Trail::Place> places;
	std::vector<const Mission *> dropped;
	std::vector<const System *> unknown;
};
