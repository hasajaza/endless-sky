/* ReadersMap.cpp
Copyright (c) 2026 by the Endless Sky Accessibility contributors

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

Endless Sky is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program. If not, see <https://www.gnu.org/licenses/>.
*/

// Readers for the galaxy map (all its modes) and the job board / missions map.

#include "AccessReaders.h"

#include "AccessContext.h"
#include "AccessFlight.h"
#include "AccessFormat.h"
#include "AccessInspector.h"
#include "AccessSpeech.h"

#include "../Command.h"
#include "../DistanceMap.h"
#include "../GameData.h"
#include "../Government.h"
#include "../Mission.h"
#include "../Planet.h"
#include "../PlayerInfo.h"
#include "../SDL.h"
#include "../Ship.h"
#include "../ShipJumpNavigation.h"
#include "../StellarObject.h"
#include "../System.h"
#include "../Trade.h"

#include <algorithm>
#include <set>

using namespace std;

namespace {
	// The game shows trade prices only for systems with an inhabited planet
	// the flagship can land on.
	bool HasMarket(const System *system)
	{
		return system && system->IsInhabited(AccessContext::Player().Flagship());
	}



	string SystemName(const System *system)
	{
		if(!system)
			return "no system";
		PlayerInfo &player = AccessContext::Player();
		if(player.KnowsName(*system))
			return system->DisplayName();
		// The game names mission destinations; stopovers and waypoints are
		// named in the mission text, so name them too.
		for(const Mission &mission : player.Missions())
		{
			if(!mission.IsVisible())
				continue;
			for(const Planet *planet : mission.Stopovers())
				if(planet->IsInSystem(system))
					return system->DisplayName();
			if(mission.Waypoints().contains(system))
				return system->DisplayName();
		}
		return "unexplored system";
	}

	// Everything a sighted player can read about a system on the map.
	string SystemInfo(MapPanel &map, const System *system, bool withPlanets)
	{
		PlayerInfo &player = AccessContext::Player();
		if(!system)
			return "No system selected.";
		vector<string> parts;
		parts.push_back(SystemName(system));
		bool canView = player.CanView(*system);
		if(system == player.GetSystem())
			parts.push_back("your current system");
		// In the outfitter and shipyard maps, whether the chosen item is sold here.
		string id = map.AccessibilityId();
		if(canView && (id == "MapOutfitterPanel" || id == "MapShipyardPanel"))
		{
			string item;
			if(id == "MapOutfitterPanel")
			{
				if(const Outfit *outfit = AccessInspector::MapOutfit(static_cast<MapOutfitterPanel &>(map)))
					item = outfit->DisplayName();
			}
			else if(const Ship *ship = AccessInspector::MapShipModel(static_cast<MapShipyardPanel &>(map)))
				item = ship->DisplayModelName();
			if(!item.empty())
			{
				double value = AccessInspector::SystemValue(map, system);
				parts.push_back(value == 1. ? "sells " + item : value == .5 ? "you have " + item + " stored here"
					: "does not sell " + item);
			}
		}
		if(canView && system->GetGovernment())
			parts.push_back(system->GetGovernment()->DisplayName());
		if(!player.HasVisited(*system))
			parts.push_back("not visited");
		if(player.Flagship() && player.Flagship()->IsRestrictedFrom(*system))
			parts.push_back("your flagship is restricted from entering");
		const DistanceMap &distance = AccessInspector::Distances(map);
		if(system != player.GetSystem())
		{
			if(distance.HasRoute(*system))
			{
				int days = distance.Days(*system);
				parts.push_back(AccessFormat::Plural(days, "jump") + " away");
			}
			else
				parts.push_back("no known route");
		}
		Point delta = system->Position() - (player.GetSystem() ? player.GetSystem()->Position() : Point());
		if(system != player.GetSystem())
			parts.push_back(AccessFormat::CompassDirection(delta) + " of here");
		// Missions involving this system.
		int missions = 0;
		for(const Mission &mission : player.Missions())
			if(mission.IsVisible() && ((mission.Destination() && mission.Destination()->IsInSystem(system))
					|| mission.Waypoints().contains(system)))
				++missions;
		if(missions)
			parts.push_back(AccessFormat::Plural(missions, "mission") + " here");
		// The price of the trade good chosen with Up and Down, if known.
		int commodity = AccessInspector::Commodity(map);
		const auto &commodities = GameData::Commodities();
		if(canView && commodity >= 0 && commodity < static_cast<int>(commodities.size()))
		{
			// Like the game's map: only inhabited systems have a market,
			// even though every system has price data.
			const string &name = commodities[static_cast<size_t>(commodity)].name;
			if(!HasMarket(system))
				parts.push_back("no trading here, uninhabited");
			else if(system->Trade(name))
				parts.push_back(name + " " + AccessFormat::Credits(system->Trade(name)));
		}
		else if(!canView && commodity >= 0 && commodity < static_cast<int>(commodities.size()))
			parts.push_back(commodities[static_cast<size_t>(commodity)].name + " price unknown");
		string text = AccessFormat::List(parts) + ".";
		if(withPlanets && canView)
		{
			vector<string> planets;
			set<const Planet *> shown;
			for(const StellarObject &object : system->Objects())
				if(object.HasSprite() && object.HasValidPlanet())
				{
					const Planet *planet = object.GetPlanet();
					if(planet->IsWormhole() || !planet->IsAccessible(player.Flagship()) || shown.contains(planet))
						continue;
					shown.insert(planet);
					string line = planet->DisplayName();
					if(player.HasVisited(*planet))
					{
						vector<string> services;
						if(planet->HasNamedPort())
							services.push_back("spaceport");
						if(planet->HasShipyard())
							services.push_back("shipyard");
						if(planet->HasOutfitter())
							services.push_back("outfitter");
						if(!services.empty())
							line += " with " + AccessFormat::List(services);
					}
					planets.push_back(line);
				}
			if(!planets.empty())
				text += " Planets: " + AccessFormat::List(planets) + ".";
		}
		return text;
	}

	string RouteInfo()
	{
		PlayerInfo &player = AccessContext::Player();
		const vector<const System *> &plan = player.TravelPlan();
		if(plan.empty())
			return "No route planned.";
		string text = "Route: " + AccessFormat::Plural(static_cast<int64_t>(plan.size()), "jump") + " to "
			+ SystemName(plan.front());
		const Ship *flagship = player.Flagship();
		if(flagship)
		{
			double fuel = flagship->FuelFraction() * flagship->Attributes().Get("fuel capacity");
			double needed = 0.;
			const System *from = player.GetSystem();
			for(auto it = plan.rbegin(); it != plan.rend(); ++it)
			{
				needed += flagship->JumpNavigation().GetCheapestJumpType(from, *it).second;
				from = *it;
			}
			text += ", needs " + AccessFormat::Integer(needed) + " fuel, you have " + AccessFormat::Integer(fuel);
			if(needed > fuel)
				text += ", not enough fuel for the whole route: land on an inhabited planet on the way to refuel";
		}
		return text + ".";
	}



	// Systems the player's visible missions still need to reach, with the
	// mission name: destinations, unvisited waypoints and stopovers.
	vector<pair<const System *, string>> MissionSystems()
	{
		vector<pair<const System *, string>> result;
		set<const System *> added;
		PlayerInfo &player = AccessContext::Player();
		for(const Mission &mission : player.Missions())
		{
			if(!mission.IsVisible())
				continue;
			vector<const System *> systems;
			if(mission.Destination() && mission.Destination()->GetSystem())
				systems.push_back(mission.Destination()->GetSystem());
			for(const System *system : mission.Waypoints())
				if(!mission.VisitedWaypoints().contains(system))
					systems.push_back(system);
			for(const Planet *planet : mission.Stopovers())
				if(!mission.VisitedStopovers().contains(planet) && planet->GetSystem())
					systems.push_back(planet->GetSystem());
			for(const System *system : systems)
				if(system != player.GetSystem() && added.insert(system).second)
					result.emplace_back(system, mission.DisplayName());
		}
		return result;
	}

	class MapReader : public AccessReader {
	public:
		MapReader(Panel &panel) : AccessReader(panel), map(static_cast<MapPanel &>(panel)) {}

		string Title() override
		{
			string id = panel.AccessibilityId();
			if(id == "MapShipyardPanel")
				return "Map of shipyards";
			if(id == "MapOutfitterPanel")
				return "Map of outfitters";
			return "Galaxy map";
		}

		void OnOpen() override
		{
			PlayerInfo &player = Player();
			string text = Title() + ". You are in " + SystemName(player.GetSystem()) + ". ";
			const System *selected = AccessInspector::SelectedSystem(map);
			if(selected && selected != player.GetSystem())
				text += "Selected: " + SystemInfo(map, selected, false) + " ";
			text += RouteInfo() + " ";
			vector<pair<const System *, string>> missions = MissionSystems();
			if(!missions.empty())
			{
				vector<string> names;
				for(const auto &it : missions)
					names.push_back(SystemName(it.first) + " for " + it.second);
				text += "Mission destinations: " + AccessFormat::List(names) + ". ";
			}
			text += "Left and Right arrows choose a destination, Enter plans the route.";
			Say(text, SpeechPriority::FOCUS);
		}

		void OnReturn() override
		{
			Say(Title() + ". Selected: " + SystemInfo(map, AccessInspector::SelectedSystem(map), false),
				SpeechPriority::FOCUS);
		}

		string Summary() override
		{
			return "Selected: " + SystemInfo(map, AccessInspector::SelectedSystem(map), true) + " " + RouteInfo();
		}

		vector<string> Keys() override
		{
			vector<string> keys = {
				"Left and Right arrows choose a destination: mission destinations first, then reachable "
					"systems, nearest first",
				"Enter plans a route to the chosen destination; then close the map and press the jump key",
				"Shift Enter adds the chosen destination as one more stop after the end of the route",
				"W plans one route through all your mission destinations, each time to the nearest next one",
				"Up and Down choose a trade good, such as Food or Medical; after that, Left and Right also say "
					"its price in each system, to find where to buy cheap and sell high",
				"R sorts the destinations by the chosen trade good's price: cheapest first, most expensive "
					"first, or back to nearest first",
				"Tab or the jump key add the next hyperspace link to your route; hold Shift to extend the route",
				"Backspace or Delete removes the last jump of the route",
				"F finds a system or planet by name",
				"Control plus arrows browse systems: route, nearby, missions, all known, and planets",
				"Control plus Enter plans a route to the system under the review cursor",
				"C sends your escorts to the selected system",
				"P ports, T stars, S shipyards, O outfitters and I missions map modes",
				"In the shipyard and outfitter maps, Up and Down choose a ship or outfit and say where it is "
					"sold, nearest first; then Left and Right go only through the systems that sell it and that "
					"you can plan a route to, and R sorts them nearest or farthest first",
				"Plus and minus zoom, M, D or Escape close the map"};
			return keys;
		}

		bool PreKey(int32_t key, uint16_t mod) override
		{
			// Shift+Enter: add the chosen destination as one more stop on the route.
			if((key == SDLK_RETURN || key == SDLK_KP_ENTER) && (mod & KMOD_SHIFT)
					&& !(mod & (KMOD_CTRL | KMOD_ALT | KMOD_GUI)) && destinationIndex >= 0
					&& destinationIndex < static_cast<int>(destinations.size()))
			{
				Say(AddStop(destinations[static_cast<size_t>(destinationIndex)].first));
				return true;
			}
			if(mod & (KMOD_CTRL | KMOD_ALT | KMOD_GUI | KMOD_SHIFT))
				return false;
			if(key == 'w' && string(panel.AccessibilityId()) == "MapDetailPanel")
			{
				Say(PlanAllMissions());
				return true;
			}
			if(key == 'r' && string(panel.AccessibilityId()) == "MapDetailPanel")
			{
				Say(CycleSort());
				return true;
			}
			if(key == 'r' && IsSalesMap())
			{
				Say(CycleSalesSort());
				return true;
			}
			if(key == SDLK_LEFT || key == SDLK_RIGHT)
			{
				// In the outfitter and shipyard maps the list follows the chosen item.
				if(IsSalesMap() && SalesItemPointer() != builtFor)
				{
					destinations.clear();
					destinationIndex = -1;
				}
				BuildDestinations();
				if(destinations.empty())
				{
					if(IsSalesMap() && SalesItemPointer())
						Say("No system that you can plan a route to sells " + SalesItemName() + ".");
					else
						Say("No known systems to travel to.");
					return true;
				}
				// No wrapping: Left at the first destination and Right at the
				// last one say so and stay, so Left always goes back to the
				// destination heard before.
				int count = static_cast<int>(destinations.size());
				string edge;
				if(destinationIndex < 0)
					destinationIndex = 0;
				else if(key == SDLK_RIGHT && destinationIndex + 1 >= count)
					edge = "Last destination. ";
				else if(key == SDLK_LEFT && destinationIndex <= 0)
					edge = "First destination. ";
				else
					destinationIndex += (key == SDLK_RIGHT) ? 1 : -1;
				const auto &it = destinations[static_cast<size_t>(destinationIndex)];
				string text = edge + (it.second.empty() ? string() : "Mission " + it.second + ": ");
				Say(text + SystemInfo(map, it.first, false) + " " + to_string(destinationIndex + 1) + " of "
					+ to_string(count) + ".");
				return true;
			}
			if((key == SDLK_RETURN || key == SDLK_KP_ENTER) && destinationIndex >= 0
					&& destinationIndex < static_cast<int>(destinations.size()))
			{
				const System *system = destinations[static_cast<size_t>(destinationIndex)].first;
				AccessInspector::SetSelectedSystem(map, system);
				AccessInspector::Select(map, system);
				stops.assign(1, system);
				Later(1, [this]()
				{
					if(Player().TravelPlan().empty())
						Say(NoRouteHelp(AccessInspector::SelectedSystem(map)));
					else
						Say(RouteInfo() + (Player().GetPlanet()
							? " Now close the map with " + CloseKey() + ", press D to take off, then press "
								+ JumpKey() + " in space to jump. On a planet, " + JumpKey() + " opens the job board."
							: " Now close the map with " + CloseKey() + " and press " + JumpKey() + " to jump."));
				});
				return true;
			}
			return false;
		}

		void PostKey(int32_t key, uint16_t mod) override
		{
			if(key == SDLK_TAB || key == SDLK_BACKSPACE || key == SDLK_DELETE || Command(key).Has(Command::JUMP))
				Later(1, [this]()
				{
					Say(SystemName(AccessInspector::SelectedSystem(map)) + ". " + RouteInfo());
				});
			else if(key == SDLK_UP || key == SDLK_DOWN)
				Later(1, [this]()
				{
					// Another trade good: the price order must be made again.
					if(sortMode)
					{
						destinations.clear();
						destinationIndex = -1;
					}
					string id = panel.AccessibilityId();
					if(id == "MapDetailPanel" && AccessInspector::PlanetViewSelected(static_cast<MapDetailPanel &>(panel)))
						Say(PlanetCard());
					else if(id == "MapOutfitterPanel" || id == "MapShipyardPanel")
						Say(SalesItem());
					else
						Say(Coloring());
				});
			else if(key == 'c')
				Say("Escorts ordered to " + SystemName(AccessInspector::SelectedSystem(map)) + ".");
		}

		void BuildReview(vector<ReviewGroup> &groups) override
		{
			PlayerInfo &player = Player();
			auto makeItem = [this](const System *system, const string &prefix)
			{
				ReviewItem item([this, system, prefix]()
				{
					return prefix + SystemInfo(map, system, false);
				}, [this, system]()
				{
					AccessInspector::SetSelectedSystem(map, system);
					AccessInspector::Select(map, system);
					Say("Selected " + SystemName(system) + ". " + RouteInfo(), SpeechPriority::REQUESTED);
					return true;
				});
				item.detail = [this, system]() { return SystemInfo(map, system, true); };
				return item;
			};

			// The current route.
			ReviewGroup route{"Route", {}};
			const vector<const System *> &plan = player.TravelPlan();
			int step = 1;
			for(auto it = plan.rbegin(); it != plan.rend(); ++it, ++step)
				route.items.push_back(makeItem(*it, "Jump " + to_string(step) + ": "));
			groups.push_back(std::move(route));

			// Known systems sorted by number of jumps.
			const DistanceMap &distance = AccessInspector::Distances(map);
			// Systems drawn on the map: seen ones (unexplored ones are not named).
			vector<const System *> known;
			for(const auto &it : GameData::Systems())
			{
				const System &system = it.second;
				if(system.IsValid() && !system.Inaccessible() && player.HasSeen(system))
					known.push_back(&system);
			}
			vector<const System *> nearby;
			for(const System *system : known)
				if(distance.HasRoute(*system) && system != player.GetSystem())
					nearby.push_back(system);
			sort(nearby.begin(), nearby.end(), [&distance](const System *a, const System *b)
			{
				int da = distance.Days(*a);
				int db = distance.Days(*b);
				return da != db ? da < db : a->DisplayName() < b->DisplayName();
			});
			ReviewGroup near{"Reachable systems, nearest first", {}};
			for(size_t i = 0; i < nearby.size() && i < 60; ++i)
				near.items.push_back(makeItem(nearby[i], ""));
			groups.push_back(std::move(near));

			// Mission destinations.
			ReviewGroup missions{"Mission destinations", {}};
			set<const System *> added;
			for(const Mission &mission : player.Missions())
			{
				if(!mission.IsVisible())
					continue;
				vector<const System *> systems;
				if(mission.Destination() && mission.Destination()->GetSystem())
					systems.push_back(mission.Destination()->GetSystem());
				for(const System *system : mission.Waypoints())
					if(!mission.VisitedWaypoints().contains(system))
						systems.push_back(system);
				for(const Planet *planet : mission.Stopovers())
					if(!mission.VisitedStopovers().contains(planet) && planet->GetSystem())
						systems.push_back(planet->GetSystem());
				for(const System *system : systems)
					missions.items.push_back(makeItem(system, mission.DisplayName() + ": "));
				(void)added;
			}
			groups.push_back(std::move(missions));

			// Alphabetical list.
			sort(known.begin(), known.end(), [&player](const System *a, const System *b)
			{
				return SystemName(a) < SystemName(b);
			});
			ReviewGroup all{"All known systems, alphabetical", {}};
			for(const System *system : known)
				if(player.KnowsName(*system))
					all.items.push_back(makeItem(system, ""));
			groups.push_back(std::move(all));

			// Screen details of the selected system (prices, planets).
			AddScreenText(groups, true);
		}

	private:
		// The chosen trade good, or an empty string.
		string TradeGood()
		{
			int commodity = AccessInspector::Commodity(map);
			const vector<Trade::Commodity> &commodities = GameData::Commodities();
			if(commodity < 0 || commodity >= static_cast<int>(commodities.size()))
				return string();
			return commodities[static_cast<size_t>(commodity)].name;
		}

		// R: nearest first, cheapest first, most expensive first.
		string CycleSort()
		{
			string good = TradeGood();
			if(good.empty())
				return "First choose a trade good with Up and Down; then R sorts the systems by its price.";
			sortMode = (sortMode + 1) % 3;
			destinations.clear();
			destinationIndex = -1;
			BuildDestinations();
			string text = sortMode == 0 ? "Nearest first: mission destinations, then reachable systems."
				: string(sortMode == 1 ? "Cheapest " : "Most expensive ") + good + " first, "
					+ AccessFormat::Plural(static_cast<int64_t>(destinations.size()), "system")
					+ " with a known price.";
			return text + " Left and Right go through them.";
		}

		// Mission destinations first, then reachable known systems by distance;
		// or, sorted by price, the known markets of the chosen trade good.
		// The stops of the planned route, in order, and the route itself.
		string StopsText()
		{
			const vector<const System *> &plan = Player().TravelPlan();
			if(plan.empty())
				return "No route planned.";
			// Only stops still on the route count.
			vector<string> names;
			for(const System *stop : stops)
				if(find(plan.begin(), plan.end(), stop) != plan.end())
					names.push_back(SystemName(stop));
			string text;
			if(names.size() > 1)
			{
				text = "Route with " + to_string(names.size()) + " stops: ";
				for(size_t i = 0; i < names.size(); ++i)
					text += (i ? ", then " : "") + names[i];
				text += ". ";
			}
			return text + RouteInfo();
		}

		// Shift+Enter: the route goes on from its last system to this one.
		string AddStop(const System *system)
		{
			PlayerInfo &player = Player();
			vector<const System *> &plan = player.TravelPlan();
			if(plan.empty())
			{
				AccessInspector::SetSelectedSystem(map, system);
				AccessInspector::Select(map, system);
				stops.assign(1, system);
				return plan.empty() ? NoRouteHelp(system) : StopsText();
			}
			if(system == plan.front())
				return SystemName(system) + " is already the end of the route.";
			if(stops.empty() || find(plan.begin(), plan.end(), stops.back()) == plan.end())
				stops.assign(1, plan.front());
			size_t before = plan.size();
			AccessInspector::SetSelectedSystem(map, system);
			// The map adds to the route when Shift is held, as it is now.
			AccessInspector::Select(map, system);
			if(plan.size() == before)
				return "No known route from " + SystemName(plan.front()) + " to " + SystemName(system) + ".";
			stops.push_back(system);
			return "Added " + SystemName(system) + " as the next stop. " + StopsText();
		}

		// W: one route through every mission system, each time to the nearest
		// one not visited yet.
		string PlanAllMissions()
		{
			PlayerInfo &player = Player();
			Ship *flagship = player.Flagship();
			if(!flagship)
				return "No flagship.";
			if(flagship->IsEnteringHyperspace())
				return "Wait until the jump is over.";
			vector<const System *> toVisit;
			for(const auto &it : MissionSystems())
				toVisit.push_back(it.first);
			if(toVisit.empty())
				return "No mission destinations to plan a route through.";
			vector<const System *> plan;
			vector<const System *> order;
			vector<string> unreachable;
			const System *from = player.GetSystem();
			while(!toVisit.empty())
			{
				DistanceMap distance(player, from);
				auto best = toVisit.end();
				for(auto it = toVisit.begin(); it != toVisit.end(); ++it)
					if(distance.HasRoute(**it) && (best == toVisit.end() || distance.Days(**it) < distance.Days(**best)))
						best = it;
				if(best == toVisit.end())
				{
					for(const System *system : toVisit)
						unreachable.push_back(SystemName(system));
					break;
				}
				vector<const System *> leg = distance.Plan(**best);
				plan.insert(plan.begin(), leg.begin(), leg.end());
				order.push_back(*best);
				from = *best;
				toVisit.erase(best);
			}
			if(order.empty())
				return "No known route to any of your mission destinations.";
			flagship->SetTargetSystem(nullptr);
			player.TravelPlan() = plan;
			player.SetTravelDestination(nullptr);
			stops = order;
			destinations.clear();
			destinationIndex = -1;
			string text = "Planned a route through your missions, nearest first. " + StopsText();
			if(!unreachable.empty())
				text += " No known route yet to " + AccessFormat::List(unreachable) + ".";
			return text;
		}

		bool IsSalesMap()
		{
			string id = panel.AccessibilityId();
			return id == "MapOutfitterPanel" || id == "MapShipyardPanel";
		}

		// The outfit or ship model chosen in the outfitter or shipyard map.
		const void *SalesItemPointer()
		{
			string id = panel.AccessibilityId();
			if(id == "MapOutfitterPanel")
				return AccessInspector::MapOutfit(static_cast<MapOutfitterPanel &>(panel));
			if(id == "MapShipyardPanel")
				return AccessInspector::MapShipModel(static_cast<MapShipyardPanel &>(panel));
			return nullptr;
		}

		string SalesItemName()
		{
			string id = panel.AccessibilityId();
			if(id == "MapOutfitterPanel")
			{
				const Outfit *outfit = AccessInspector::MapOutfit(static_cast<MapOutfitterPanel &>(panel));
				return outfit ? outfit->DisplayName() : string();
			}
			if(id == "MapShipyardPanel")
			{
				const Ship *ship = AccessInspector::MapShipModel(static_cast<MapShipyardPanel &>(panel));
				return ship ? ship->DisplayModelName() : string();
			}
			return string();
		}

		// R in the outfitter and shipyard maps: nearest or farthest seller first.
		string CycleSalesSort()
		{
			if(!SalesItemPointer())
				return "First choose an item with Up and Down; then R sorts the systems that sell it.";
			sortMode = sortMode ? 0 : 1;
			destinations.clear();
			destinationIndex = -1;
			BuildDestinations();
			return string(sortMode ? "Farthest first: " : "Nearest first: ")
				+ AccessFormat::Plural(static_cast<int64_t>(destinations.size()), "system") + " you can reach sell "
				+ SalesItemName() + ". Left and Right go through them.";
		}

		void BuildDestinations()
		{
			if(!destinations.empty())
				return;
			PlayerInfo &player = Player();
			// Outfitter and shipyard maps: only the systems that sell the chosen
			// item and that a route can be planned to.
			if(IsSalesMap() && SalesItemPointer())
			{
				builtFor = SalesItemPointer();
				const DistanceMap &distance = AccessInspector::Distances(map);
				vector<pair<int, const System *>> sellers;
				for(const auto &it : GameData::Systems())
				{
					const System &system = it.second;
					if(!system.IsValid() || system.Inaccessible() || !player.CanView(system))
						continue;
					if(AccessInspector::SystemValue(map, &system) != 1.)
						continue;
					if(&system == player.GetSystem())
						sellers.emplace_back(0, &system);
					else if(distance.HasRoute(system))
						sellers.emplace_back(distance.Days(system), &system);
				}
				bool farthest = sortMode == 1;
				sort(sellers.begin(), sellers.end(), [farthest](const auto &a, const auto &b)
				{
					if(a.first != b.first)
						return farthest ? a.first > b.first : a.first < b.first;
					return a.second->DisplayName() < b.second->DisplayName();
				});
				for(const auto &it : sellers)
					destinations.emplace_back(it.second, string());
				return;
			}
			string good = sortMode ? TradeGood() : string();
			if(!good.empty())
			{
				vector<const System *> markets;
				for(const auto &it : GameData::Systems())
				{
					const System &system = it.second;
					if(system.IsValid() && !system.Inaccessible() && player.CanView(system) && HasMarket(&system)
							&& system.Trade(good))
						markets.push_back(&system);
				}
				bool cheapest = sortMode == 1;
				const DistanceMap &distance = AccessInspector::Distances(map);
				sort(markets.begin(), markets.end(), [&](const System *a, const System *b)
				{
					int pa = a->Trade(good);
					int pb = b->Trade(good);
					if(pa != pb)
						return cheapest ? pa < pb : pa > pb;
					int da = a == player.GetSystem() ? 0 : distance.HasRoute(*a) ? distance.Days(*a) : 9999;
					int db = b == player.GetSystem() ? 0 : distance.HasRoute(*b) ? distance.Days(*b) : 9999;
					return da != db ? da < db : SystemName(a) < SystemName(b);
				});
				for(const System *system : markets)
					destinations.emplace_back(system, string());
				return;
			}
			set<const System *> added;
			const DistanceMap &distance = AccessInspector::Distances(map);
			// Mission systems nearest first; say when one lies on the way to another.
			vector<pair<const System *, string>> missions;
			for(const auto &it : MissionSystems())
				if(added.insert(it.first).second)
					missions.push_back(it);
			auto days = [&distance](const System *system)
			{
				return distance.HasRoute(*system) ? distance.Days(*system) : 9999;
			};
			stable_sort(missions.begin(), missions.end(), [&days](const auto &a, const auto &b)
			{
				return days(a.first) < days(b.first);
			});
			for(auto &it : missions)
			{
				for(const auto &other : missions)
				{
					if(other.first == it.first || !distance.HasRoute(*other.first))
						continue;
					vector<const System *> plan = distance.Plan(*other.first);
					if(find(plan.begin(), plan.end(), it.first) != plan.end())
					{
						it.second += ", on the way to " + SystemName(other.first);
						break;
					}
				}
				destinations.push_back(it);
			}
			vector<const System *> nearby;
			for(const auto &it : GameData::Systems())
			{
				const System &system = it.second;
				if(system.IsValid() && !system.Inaccessible() && player.HasSeen(system)
						&& &system != player.GetSystem() && distance.HasRoute(system) && !added.contains(&system))
					nearby.push_back(&system);
			}
			sort(nearby.begin(), nearby.end(), [&distance](const System *a, const System *b)
			{
				int da = distance.Days(*a);
				int db = distance.Days(*b);
				return da != db ? da < db : SystemName(a) < SystemName(b);
			});
			for(const System *system : nearby)
				destinations.emplace_back(system, string());
		}

		// No known route: the systems in between are not on the star map yet.
		// Suggest the reachable system closest to the destination, and make it
		// the current choice so Enter plans a route there.
		string NoRouteHelp(const System *target)
		{
			string name = SystemName(target);
			string text = "No known route to " + name + ". The systems in between are not on your map yet. "
				"Buy a map at an outfitter, or travel toward it to discover the way.";
			if(!target)
				return text;
			BuildDestinations();
			const DistanceMap &distance = AccessInspector::Distances(map);
			int best = -1;
			double bestDistance = target->Position().Distance(Player().GetSystem()->Position());
			for(size_t i = 0; i < destinations.size(); ++i)
			{
				const System *system = destinations[i].first;
				if(system == target || !distance.HasRoute(*system))
					continue;
				double d = target->Position().Distance(system->Position());
				if(d < bestDistance)
				{
					bestDistance = d;
					best = static_cast<int>(i);
				}
			}
			if(best < 0)
				return text;
			destinationIndex = best;
			const System *closest = destinations[static_cast<size_t>(best)].first;
			return text + " The closest system you can reach in that direction is " + SystemName(closest) + ", "
				+ AccessFormat::Plural(distance.Days(*closest), "jump")
				+ " away. Press Enter again to plan a route there.";
		}

		static string CloseKey()
		{
			return Command::MAP.HasBinding() ? AccessFormat::FriendlyKey(Command::MAP.KeyName()) + " or Escape"
				: string("Escape");
		}

		static string JumpKey()
		{
			return Command::JUMP.HasBinding() ? AccessFormat::FriendlyKey(Command::JUMP.KeyName())
				: string("the jump key");
		}

		string PlanetCard()
		{
			const Planet *planet = AccessInspector::SelectedCard(static_cast<MapDetailPanel &>(panel));
			if(!planet)
				return "No planet selected.";
			string text = "Planet " + planet->DisplayName();
			if(Player().HasVisited(*planet))
			{
				vector<string> services;
				if(planet->HasNamedPort())
					services.push_back("spaceport");
				if(planet->HasShipyard())
					services.push_back("shipyard");
				if(planet->HasOutfitter())
					services.push_back("outfitter");
				if(!services.empty())
					text += ", " + AccessFormat::List(services);
			}
			else
				text += ", not visited";
			return text + ".";
		}

		// The outfit or ship chosen with Up and Down in the outfitter or
		// shipyard map, and the known systems that sell it, nearest first.
		string SalesItem()
		{
			string id = panel.AccessibilityId();
			string name;
			int64_t cost = 0;
			bool outfits = id == "MapOutfitterPanel";
			if(outfits)
			{
				const Outfit *outfit = AccessInspector::MapOutfit(static_cast<MapOutfitterPanel &>(panel));
				if(!outfit)
					return "No outfit selected.";
				name = outfit->DisplayName();
				cost = outfit->Cost();
			}
			else
			{
				const Ship *ship = AccessInspector::MapShipModel(static_cast<MapShipyardPanel &>(panel));
				if(!ship)
					return "No ship selected.";
				name = ship->DisplayModelName();
				cost = ship->Cost();
			}
			PlayerInfo &player = Player();
			const DistanceMap &distance = AccessInspector::Distances(map);
			vector<pair<int, const System *>> sold;
			vector<string> stored;
			for(const auto &it : GameData::Systems())
			{
				const System &system = it.second;
				if(!system.IsValid() || system.Inaccessible() || !player.CanView(system))
					continue;
				double value = AccessInspector::SystemValue(map, &system);
				int jumps = &system == player.GetSystem() ? 0 : distance.HasRoute(system) ? distance.Days(system) : 9999;
				if(value == 1.)
					sold.emplace_back(jumps, &system);
				else if(value == .5)
					stored.push_back(SystemName(&system));
			}
			sort(sold.begin(), sold.end(), [](const auto &a, const auto &b)
			{
				return a.first != b.first ? a.first < b.first : a.second->DisplayName() < b.second->DisplayName();
			});
			string text = name + ", " + AccessFormat::Credits(cost) + ". ";
			if(sold.empty())
				text += "Not sold in any system you know.";
			else
			{
				vector<string> places;
				for(size_t i = 0; i < sold.size() && i < 5; ++i)
				{
					int jumps = sold[i].first;
					places.push_back(SystemName(sold[i].second) + (jumps == 0 ? string(", here")
						: jumps == 9999 ? string(", no known route") : ", " + AccessFormat::Plural(jumps, "jump")));
				}
				text += "Sold in " + AccessFormat::Plural(static_cast<int64_t>(sold.size()), "system") + ": "
					+ AccessFormat::List(places);
				if(sold.size() > 5)
					text += ", and " + to_string(sold.size() - 5) + " more";
				text += ". Left and Right go through the ones you can reach.";
			}
			if(!stored.empty())
				text += string(outfits ? " In your storage in: " : " You have one parked in: ")
					+ AccessFormat::List(stored) + ".";
			return text;
		}

		string Coloring()
		{
			int commodity = AccessInspector::Commodity(map);
			const auto &commodities = GameData::Commodities();
			if(commodity >= 0 && commodity < static_cast<int>(commodities.size()))
			{
				const string &name = commodities[static_cast<size_t>(commodity)].name;
				string text = "Trade good " + name;
				const System *system = Player().GetSystem();
				if(system && Player().CanView(*system) && HasMarket(system) && system->Trade(name))
					text += ": " + AccessFormat::Credits(system->Trade(name)) + " here in " + SystemName(system);
				else if(system && !HasMarket(system))
					text += ". No trading here in " + SystemName(system);
				// Also give the price at the destination chosen with Left and
				// Right, so goods can be compared without moving away from it.
				if(destinationIndex >= 0 && destinationIndex < static_cast<int>(destinations.size()))
				{
					const System *chosen = destinations[static_cast<size_t>(destinationIndex)].first;
					if(Player().CanView(*chosen) && !HasMarket(chosen))
						text += ". No trading in " + SystemName(chosen) + ": it is uninhabited";
					else if(Player().CanView(*chosen) && chosen->Trade(name))
						text += ". " + AccessFormat::Credits(chosen->Trade(name)) + " in " + SystemName(chosen);
					else
						text += ". Price in " + SystemName(chosen) + " unknown: you have not been there or bought a map"
							" covering it";
					return text + ".";
				}
				return text + ". Left and Right now also say its price in each system.";
			}
			return "Map colouring changed";
		}

	private:
		MapPanel &map;
		vector<pair<const System *, string>> destinations;
		int destinationIndex = -1;
		// Order of the destinations: 0 nearest first, 1 cheapest first, 2 most
		// expensive first (by the price of the chosen trade good). In the
		// outfitter and shipyard maps: 0 nearest first, 1 farthest first.
		int sortMode = 0;
		// The item the outfitter or shipyard map destinations were made for.
		const void *builtFor = nullptr;
		// The stops of the route planned here, in order.
		vector<const System *> stops;
	};



	class MissionReader : public AccessReader {
	public:
		MissionReader(Panel &panel) : AccessReader(panel), missions(static_cast<MissionPanel &>(panel)) {}

		string Title() override { return "Missions"; }

		void OnOpen() override
		{
			const auto &available = AccessInspector::Available(missions);
			int accepted = 0;
			for(const Mission &mission : AccessInspector::Accepted(missions))
				accepted += mission.IsVisible();
			Say("Missions. " + AccessFormat::Plural(static_cast<int64_t>(available.size()), "job") + " available, "
				+ AccessFormat::Integer(accepted) + " accepted. " + Space() + " " + Current(),
				SpeechPriority::FOCUS);
		}

		void OnReturn() override
		{
			Say("Missions. " + Current(), SpeechPriority::FOCUS);
		}

		string Summary() override
		{
			return Space() + " " + Current();
		}

		vector<string> Keys() override
		{
			return {"Left arrow: available jobs. Right arrow: your accepted missions",
				"Up and Down arrows choose a mission", "A accepts the selected job",
				"Shift A aborts the selected accepted mission", "M or Escape close",
				"Control plus Down arrow lists all jobs and missions; Control plus Space reads one in full"};
		}

		void PostKey(int32_t key, uint16_t mod) override
		{
			if(key == SDLK_UP || key == SDLK_DOWN || key == SDLK_LEFT || key == SDLK_RIGHT)
				Say(Current());
			else if(key == 'a' && !(mod & KMOD_SHIFT))
				Later(1, [this]() { Say(Space() + " " + Current()); });
		}

		void BuildReview(vector<ReviewGroup> &groups) override
		{
			// First: the mission selected with the arrow keys, so that
			// Control+Space reads that one in full.
			ReviewGroup selected{"Selected mission", {}};
			selected.items.emplace_back([this]() { return Current(); });
			selected.items.back().detail = [this]() { return Current(); };
			groups.push_back(std::move(selected));
			ReviewGroup available{"Available jobs", {}};
			for(const Mission &mission : AccessInspector::Available(missions))
			{
				const Mission *m = &mission;
				available.items.emplace_back([this, m]() { return Describe(*m, true); });
				available.items.back().detail = [m]() { return AccessFlight::MissionSummary(*m, false); };
			}
			groups.push_back(std::move(available));
			ReviewGroup accepted{"Accepted missions", {}};
			for(const Mission &mission : AccessInspector::Accepted(missions))
				if(mission.IsVisible())
				{
					const Mission *m = &mission;
					accepted.items.emplace_back([this, m]() { return Describe(*m, false); });
					accepted.items.back().detail = [m]() { return AccessFlight::MissionSummary(*m); };
				}
			groups.push_back(std::move(accepted));
		}

	private:
		string Space()
		{
			return AccessFormat::Integer(Player().Cargo().Free()) + " tons of cargo space and "
				+ AccessFormat::Plural(Player().Cargo().BunksFree(), "bunk") + " free.";
		}

		string Describe(const Mission &mission, bool isAvailable)
		{
			string text = mission.DisplayName();
			if(isAvailable && !mission.CanAccept(Player()))
				text += ", cannot accept now";
			if(mission.Deadline())
				text += ", deadline " + mission.Deadline().ToString();
			if(mission.DisplayedPayment())
				text += ", pays " + AccessFormat::Credits(mission.DisplayedPayment());
			return text;
		}

		string Current()
		{
			const auto &available = AccessInspector::Available(missions);
			const auto &accepted = AccessInspector::Accepted(missions);
			auto availableIt = AccessInspector::AvailableIt(missions);
			auto acceptedIt = AccessInspector::AcceptedIt(missions);
			if(availableIt != available.end())
			{
				int index = 1 + static_cast<int>(distance(available.begin(), availableIt));
				string text = availableIt->DisplayName() + ", job " + to_string(index) + " of "
					+ to_string(available.size()) + ". ";
				if(AccessInspector::CanAccept(missions))
					text += "Press A to accept. ";
				else if(!availableIt->HasSpace(Player()))
					text += "Not enough cargo space or bunks to accept. ";
				else
					text += "Cannot be accepted now. ";
				return text + AccessFlight::MissionSummary(*availableIt, false);
			}
			if(acceptedIt != accepted.end())
			{
				int index = 1;
				int count = 0;
				for(auto it = accepted.begin(); it != accepted.end(); ++it)
					if(it->IsVisible())
					{
						++count;
						if(it == acceptedIt)
							index = count;
					}
				return acceptedIt->DisplayName() + ", accepted mission " + to_string(index) + " of "
					+ to_string(count) + ". " + AccessFlight::MissionSummary(*acceptedIt);
			}
			if(available.empty())
				return "No jobs are available here.";
			return "No mission selected. Use the arrow keys.";
		}

	private:
		MissionPanel &missions;
	};
}



unique_ptr<AccessReader> CreateMapReader(Panel &panel, const string &id)
{
	if(id == "MissionPanel")
		return make_unique<MissionReader>(panel);
	if(id == "MapPanel" || id == "MapDetailPanel" || id == "MapShipyardPanel" || id == "MapOutfitterPanel"
			|| id == "MapSalesPanel")
		return make_unique<MapReader>(panel);
	return nullptr;
}
