/* screens.h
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

#include "../../../../source/DataFile.h"
#include "../../../../source/DataNode.h"
#include "../../../../source/text/Format.h"
#include "../../../../source/layer/Picture.h"
#include "../../../../source/layer/Read.h"

#include <map>
#include <optional>
#include <string>
#include <vector>



// A screen of the game as it was drawn, kept by tools/tour.py: as it opened, or after one press of Down. First the
// panel that has the keys, then those under it that are in sight beside it; but not space, for what its display tells
// comes from the game itself.
inline std::vector<Picture> KeptAll(const std::string &screen, const std::string &moment)
{
	std::vector<Picture> pictures;
	bool isUnder = false;
	for(const DataNode &node : DataFile("unit/data/screens/" + screen + ".txt"))
		for(const DataNode &panel : node)
		{
			const bool isNextUnder = panel.Size() > 2 && panel.Token(2) == "under";
			if(node.Token(0) != moment || panel.Token(1).empty() || (isNextUnder && panel.Token(1) == "MainPanel"))
				continue;
			if(!isUnder)
				pictures.clear();
			isUnder = isNextUnder;
			Picture &picture = *pictures.emplace(pictures.begin());
			for(const DataNode &it : panel)
			{
				const auto Place = [&it](int first) -> Picture::Place {
					return {it.Value(first), it.Value(first + 1), it.Value(first + 2), it.Value(first + 3)};
				};
				const std::string &kind = it.Token(0);
				if(kind == "text")
					picture.texts.push_back({it.Value(2), it.Value(3), it.Value(4), it.Token(1), it.Value(5) != 0.,
						it.Size() > 8 ? std::optional(it.Token(8)) : std::nullopt, it.Size() > 9, it.Token(6),
						static_cast<std::size_t>(it.Value(7))});
				else if(kind == "area")
					picture.areas.push_back({Place(1), it.Token(5)});
				else if(kind == "button")
					picture.buttons.push_back({Place(4), it.Token(1), it.Token(2) == " " ? '\0' : it.Token(2).front(),
						it.Value(3) != 0., it.Value(8) != 0.});
				else if(kind == "list")
					picture.lists.push_back({Place(2), it.Token(1), it.Value(6) != 0.,
						{static_cast<int>(it.Value(7)), static_cast<int>(it.Value(8)), static_cast<int>(it.Value(9))}});
				else if(kind == "sprite")
					picture.sprites.push_back({Place(2), it.Token(1),
						it.Size() > 7 ? std::optional(it.Token(7)) : std::nullopt, static_cast<int>(it.Value(6))});
				else if(kind == "outline")
					picture.outlines.push_back({Place(2), it.Token(1)});
				else
					picture.bars.push_back({Place(3), it.Token(1), it.Value(2)});
			}
		}
	return pictures;
}

// Of these only the panel that has the keys.
inline Picture Kept(const std::string &screen, const std::string &moment)
{
	return KeptAll(screen, moment).front();
}

// Our words, by their name in the data file.
inline std::string Words(const std::string &name, const std::map<std::string, std::string> &places)
{
	static const std::map<std::string, std::string> TEXTS = [] {
		std::map<std::string, std::string> texts;
		for(const DataNode &node : DataFile("../data/_ui/layer.txt"))
			if(node.Token(0) == "message")
				texts[node.Token(1)] = node.begin()->Token(1);
		return texts;
	}();
	const auto it = TEXTS.find(name);
	return it == TEXTS.end() ? std::string() : Format::Replace(it->second, places);
}

// What these pictures say together: the first is that of the panel that has the keys.
inline Read Whole(const std::vector<Picture> &pictures)
{
	std::vector<const Picture *> under;
	for(const Picture &picture : pictures)
		under.push_back(&picture);
	under.erase(under.begin());
	return {pictures.front(), Words, under};
}
