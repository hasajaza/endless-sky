/* Tiles.cpp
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

#include "Tiles.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <ranges>
#include <vector>

using namespace std;

namespace {
	// The chosen ones of a list whose rows are tiles.
	vector<Picture::Sprite> Chosen(const Picture &picture, const Picture::List &list, const Wording::Words &words)
	{
		vector<Picture::Sprite> tiles;
		ranges::copy_if(picture.sprites, back_inserter(tiles), [&list, &words](const Picture::Sprite &sprite) {
			return sprite.list == list.name && list.Holds(sprite.x, sprite.MiddleY())
				&& !words("tile: " + sprite.name, {}).empty(); });
		return tiles;
	}

	// What stands over the tiles in which this one is: the kind that they are of, and how many there are. It stands
	// beside none of them.
	vector<Picture::Text> Over(const Picture &picture, const Picture::List &list, const Picture::Place &chosen)
	{
		const auto rows = picture.RowsOf([&picture, &list, &chosen](const Picture::Text &text) {
			return text.list == list.name && list.Holds(text.x, text.y) && text.y < chosen.y
				&& ranges::none_of(picture.sprites, [&text, &list, &chosen](const Picture::Sprite &tile) {
					return tile.list == list.name && tile.width == chosen.width && tile.height == chosen.height
						&& tile.SpansY(text.y); }); });
		return rows.empty() ? vector<Picture::Text>() : rows.back();
	}

	// What the pictures and colours in this place mean.
	vector<string> On(const Picture::Place &place, const Picture &picture, const Picture &list,
		const Wording::Words &words)
	{
		const auto IsOn = [&place](const Picture::Place &it) {
			return place.SpansX(it.x) && place.SpansY(it.y); };
		vector<string> meanings;
		for(const Picture::Sprite &sprite : list.sprites | views::filter(IsOn))
			meanings.push_back(words("picture: " + sprite.name, {}));
		for(const Picture::Area &area : picture.areas | views::filter(IsOn))
			meanings.push_back(words("color: " + area.color, {}));
		erase(meanings, string());
		return meanings;
	}
}



Tiles::Tiles(const Picture &picture, const Wording::Words &words)
{
	const Picture::List *from = picture.ChosenList();
	isTold = from && ranges::find(picture.texts, from->name, &Picture::Text::list) != picture.texts.end();
	if(!isTold)
	{
		list = picture;
		return;
	}
	list.lists = picture.lists;
	ranges::copy_if(picture.sprites, back_inserter(list.sprites), [from](const Picture::Sprite &sprite) {
		return sprite.list == from->name; });
	about.sprites = list.sprites;
	rest.buttons = picture.buttons;
	rest.bars = picture.bars;
	ranges::copy_if(picture.sprites, back_inserter(rest.sprites), [](const Picture::Sprite &sprite) {
		return !sprite.list; });
	for(const Picture::Text &text : picture.texts)
	{
		if(!text.list)
			rest.texts.push_back(text);
		else if(text.list == from->name && text.isChosen)
			list.texts.push_back(text);
		// It stands to the right of the list or under it; a long text of a row can begin before the list.
		else if(text.list == from->name && (text.x > from->x + from->width || text.y >= from->y + from->height))
			about.texts.push_back(text);
	}
	for(const Picture::Sprite &sprite : Chosen(picture, *from, words))
	{
		const Picture::Place &tile = sprite;
		list.areas.push_back({tile, sprite.name});
		for(Picture::Text &text : list.texts)
			if(tile.SpansY(text.y))
			{
				over = Over(picture, *from, tile);
				// A long one begins before its tile.
				text.x = max(text.x, tile.x);
			}
	}
	if(!list.areas.empty() || list.texts.empty())
		return;
	const Picture::Text &row = list.texts.front();
	for(const Picture::Area &area : picture.areas)
		if(area.SpansX(row.x) && area.SpansY(row.y))
		{
			list.areas.push_back(area);
			over = Over(picture, *from, area);
		}
	AddColumns(picture);
}



void Tiles::AddIcons(string &name, Picture::Place &place, const Picture &picture, const Picture::Area &chosen,
	const Wording::Words &words) const
{
	map<string, int> counts;
	int number = 0;
	for(const Picture::Area &icon : list.areas)
	{
		if(&icon == &chosen || words("tile: " + icon.color, {}).empty())
			continue;
		const Picture::Place &spot = icon;
		const vector<string> meanings = On(spot, picture, list, words);
		if(!number || (counts.size() == 1 && !meanings.empty()))
			place = spot;
		++number;
		++counts[words("tile: " + icon.color, {})];
		for(const string &meaning : meanings)
			++counts[meaning];
	}
	for(const auto &[state, count] : counts)
	{
		const string several = words("layer: several", {{"<number>", to_string(count)}, {"<state>", state}});
		if(number > 1)
			name = Wording::Together({name, several});
		else if(state != words("tile: " + list.areas.back().color, {}))
			name = Wording::Together({name, state});
	}
}



void Tiles::AddColumns(const Picture &picture)
{
	const auto line = ranges::find_if(picture.areas, [this](const Picture::Area &area) {
		return area.IsLine() && ranges::any_of(list.areas, [&area](const Picture::Area &row) {
			return row.x == area.x && row.width == area.width; }); });
	if(line == picture.areas.end())
		return;
	const auto names = rest.RowsOf([&line](const Picture::Text &text) {
		return line->SpansX(text.x) && text.y < line->y; });
	if(names.empty())
		return;
	list.areas.push_back(*line);
	for(const Picture::Text &name : names.back())
	{
		list.texts.push_back(name);
		erase_if(rest.texts, [&name](const Picture::Text &text) { return text.x == name.x && text.y == name.y; });
	}
}
