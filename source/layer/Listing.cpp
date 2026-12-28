/* Listing.cpp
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

#include "Listing.h"

#include "Wording.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <ranges>
#include <set>
#include <utility>

using namespace std;

namespace {
	// The line over the list in which this place is, or none. It is the last one over it; and if there is only one under
	// it, that one, for a row that is still scrolling into sight comes from behind it.
	const Picture::Area *LineOver(const Picture &picture, const Picture::Area &place)
	{
		const Picture::Area *found = nullptr;
		for(const Picture::Area &area : picture.areas)
			if(area.IsLine() && area.SpansX(place.x)
					&& (!found || pair(area.y < place.y, area.y) > pair(found->y < place.y, found->y)))
				found = &area;
		return found;
	}

	// What is as wide as the list in which this place is.
	const Picture::Area *Width(const Picture &picture, const Picture::Area &place)
	{
		const Picture::Area *line = LineOver(picture, place);
		return line ? line : &place;
	}

	vector<vector<Picture::Text>> RowsAt(const Picture &picture, const Picture::Area &place)
	{
		const Picture::Area &width = *Width(picture, place);
		return picture.RowsOf([&place, &width](const Picture::Text &text) {
			return width.SpansX(text.x) && place.SpansY(text.y); });
	}

	// A caret is a line that stands upright, in the smallest area around it.
	const Picture::Area *Field(const Picture &picture)
	{
		const auto caret = ranges::find_if(picture.areas, [](const Picture::Area &area) {
			return area.width == 1. && area.height > 1.; });
		const Picture::Area *found = nullptr;
		for(const Picture::Area &area : picture.areas)
			if(caret != picture.areas.end() && area.width > 1. && area.SpansX(caret->x) && area.SpansY(caret->MiddleY())
					&& (!found || area.width * area.height < found->width * found->height))
				found = &area;
		return found;
	}

	// The chosen row of a list has an area behind it. What lies behind a whole list is larger, and what only marks a
	// value does not begin where its row does. Where more are chosen the keys are on one of them, and the others have a
	// colour of their own.
	const Picture::Area *Chosen(const Picture &picture)
	{
		const Picture::List *list = picture.ChosenList();
		const Picture::Area *found = nullptr;
		for(const Picture::Area &area : picture.areas)
		{
			if((list && !list->Holds(area.x, area.MiddleY())) || area.color == "also chosen")
				continue;
			const auto rows = RowsAt(picture, area);
			if(!rows.empty() && !area.IsLine() && area.SpansX(rows.front().front().x)
					&& (!found || area.width * area.height < found->width * found->height))
				found = &area;
		}
		return found;
	}

	const Picture::Area *LineOf(const Picture &picture, const Picture::Area *chosen)
	{
		if(chosen)
			return LineOver(picture, *chosen);
		const Picture::List *list = picture.ChosenList();
		const auto first = ranges::find_if(picture.areas, [list](const Picture::Area &area) {
			return area.IsLine() && (!list || list->Holds(area.x, area.y)); });
		return first == picture.areas.end() ? nullptr : &*first;
	}

	Listing::Heading HeadingOf(const Picture &picture, const Picture::Area *line)
	{
		Listing::Heading heading;
		if(line)
			heading.columns = Listing::Over(picture, *line);
		// Beside a title stands the name of one column at most; where there are more the first is one as well.
		if(!heading.columns.empty() && heading.columns.size() <= 2)
		{
			heading.title = Wording::Plain(heading.columns.front().text);
			// What stands behind a label is its value.
			if(heading.columns.front().IsLabel())
				heading.columns.clear();
			else
				heading.columns.erase(heading.columns.begin());
		}
		return heading;
	}

	vector<Picture::Text> Uses(const Picture &picture, const Picture::Area *line, const Wording::Words &words)
	{
		vector<Picture::Text> uses;
		for(const Picture::Text &text : picture.texts)
			if(const string use = words("use: " + text.text, {}); !use.empty()
					&& (!line || (line->SpansX(text.x) && text.y > line->y)))
			{
				uses.push_back(text);
				uses.back().text = use;
			}
		return uses;
	}

	vector<vector<Picture::Text>> Under(const Picture &picture, const Picture::Area &line)
	{
		return picture.RowsOf([&line](const Picture::Text &text) { return line.SpansX(text.x) && text.y > line.y; });
	}

	// The rows of a list, from this one up and down: each stands as far from the next as the chosen one is high.
	void AddRows(vector<Picture::Place> &rows, const Picture &picture, const Picture::Area &width, double y, double step)
	{
		const auto IsRow = [&picture, &width](double at) {
			return ranges::any_of(picture.texts, [&width, at](const Picture::Text &text) {
				return width.SpansX(text.x) && abs(text.y - at) < .5; });
		};
		for(const double next : {-step, step})
		{
			double at = y;
			while(IsRow(at))
			{
				rows.push_back({width.x, at - .5, width.width, 1.});
				at += next;
			}
		}
	}
}



vector<Picture::Text> Listing::Over(const Picture &picture, const Picture::Area &line)
{
	const auto rows = picture.RowsOf([&line](const Picture::Text &text) {
		return line.SpansX(text.x) && text.y < line.y && text.isInSight; });
	return rows.empty() ? vector<Picture::Text>() : rows.back();
}



const Picture::Text &Listing::Nearest(const vector<Picture::Text> &names, const Picture::Text &text)
{
	return *ranges::min_element(names, {}, [&text](const Picture::Text &name) { return abs(name.x - text.x); });
}



string Listing::ColumnOf(const Picture &picture, const Picture::Text &number)
{
	const Picture::Area place = {{number.x, number.y}, {}};
	const Picture::Area *line = LineOver(picture, place);
	const vector<Picture::Text> columns = line && line->y < number.y ? HeadingOf(picture, line).columns
		: vector<Picture::Text>();
	return columns.empty() ? string() : Wording::Plain(Nearest(columns, number).text) + ' ';
}



Listing::Listing(const Picture &picture, const Wording::Words &words)
	: picture(picture), field(Field(picture)), chosen(field ? nullptr : Chosen(picture)),
	width(chosen ? Width(picture, *chosen) : nullptr), line(LineOf(picture, chosen)),
	heading(HeadingOf(picture, line)), texts(chosen ? RowsAt(picture, *chosen) : vector<vector<Picture::Text>>()),
	uses(Uses(picture, line, words))
{
}



vector<vector<Picture::Text>> Listing::Numbered() const
{
	const Picture::Text &first = texts.front().front();
	auto rows = picture.RowsOf([this](const Picture::Text &text) { return chosen->SpansX(text.x); });
	erase_if(rows, [&first](const vector<Picture::Text> &row) {
		return !first.IsLabel() || !row.front().IsLabel() || row.front().x != first.x; });
	return rows;
}



vector<Picture::Place> Listing::Reached() const
{
	const bool hasUses = line && !uses.empty();
	vector<Picture::Place> rows(picture.lists.begin(), picture.lists.end());
	const double step = chosen ? ceil(chosen->height) : 0.;
	if(hasUses)
		AddUsable(rows);
	if(chosen && !line)
	{
		const auto numbered = Numbered();
		for(const vector<Picture::Text> &row : numbered)
			rows.push_back({chosen->x, row.front().y, chosen->width, 1.});
		if(numbered.empty())
			AddRows(rows, picture, *chosen, texts.front().front().y, step);
	}
	for(const Picture::Area &area : picture.areas)
		if(line && area.IsLine() && area.width == line->width && (chosen || &area == line))
		{
			for(const Picture::Text &title : Over(picture, area))
				rows.push_back({area.x, title.y, area.width, 1.});
			const auto under = Under(picture, area);
			if(chosen && !hasUses && !under.empty())
				AddRows(rows, picture, area, under.front().front().y, step);
		}
	return rows;
}



string Listing::UseOf(const Picture::Text &use) const
{
	const auto over = ranges::find(heading.columns, use.x, &Picture::Text::x);
	return over == heading.columns.end() ? use.text : use.text + ' ' + over->text;
}



bool Listing::IsUse(const Picture::Text &text) const
{
	return ranges::any_of(uses, [&text](const Picture::Text &use) { return use.x == text.x && use.y == text.y; });
}



void Listing::AddUsable(vector<Picture::Place> &rows) const
{
	const auto list = Under(picture, *line);
	const auto IsOne = [this](const Picture::Text &text) { return IsUse(text); };
	map<string, set<double>> columns;
	for(const vector<Picture::Text> &row : list)
	{
		set<double> here;
		for(const Picture::Text &text : row)
			if(!IsUse(text))
				here.insert(text.x);
		for(const Picture::Text &use : row | views::filter(IsOne))
			erase_if(columns.try_emplace(use.text, here).first->second, [&here](double x) { return !here.contains(x); });
	}
	for(const vector<Picture::Text> &row : list)
		if(ranges::any_of(row, IsOne)
				|| ranges::any_of(columns | views::values, [&row](const set<double> &all) {
					return all.size() > 1 && ranges::all_of(all, [&row](double x) {
						return ranges::find(row, x, &Picture::Text::x) != row.end(); }); }))
			rows.push_back({line->x, row.front().y, line->width, 1.});
}
