/* Picture.cpp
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

#include "Picture.h"

#include <algorithm>
#include <iterator>
#include <utility>

using namespace std;



bool Picture::Place::SpansX(double at) const
{
	return at >= x - 1. && at <= x + width;
}



bool Picture::Place::SpansY(double at) const
{
	return at >= y && at < y + height;
}



double Picture::Place::MiddleY() const
{
	return y + height / 2.;
}



bool Picture::Text::IsLabel() const
{
	return text.ends_with(':');
}



bool Picture::Area::IsLine() const
{
	return height == 1. && width > 1.;
}



bool Picture::List::Holds(double atX, double atY) const
{
	return SpansX(atX) && atY < y + height;
}



vector<vector<Picture::Text>> Picture::Rows(vector<Picture::Text> texts)
{
	ranges::stable_sort(texts, {}, [](const Picture::Text &text) { return pair(text.y, text.x); });
	vector<vector<Picture::Text>> rows;
	for(Picture::Text &text : texts)
	{
		if(rows.empty() || rows.back().front().y != text.y)
			rows.emplace_back();
		rows.back().push_back(std::move(text));
	}
	return rows;
}



vector<vector<Picture::Text>> Picture::RowsOf(const function<bool(const Text &)> &is) const
{
	vector<Text> found;
	ranges::copy_if(texts, back_inserter(found), [&is](const Text &text) { return !text.text.empty() && is(text); });
	return Rows(std::move(found));
}



vector<Picture::Text> Picture::TextsIn(const string &name) const
{
	vector<Text> found;
	ranges::copy_if(texts, back_inserter(found), [&name](const Text &text) { return text.list == name; });
	return found;
}



const Picture::List *Picture::ChosenList() const
{
	const auto it = ranges::find(lists, true, &List::isChosen);
	return it == lists.end() ? nullptr : &*it;
}
