/* Reader.cpp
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

#include "Reader.h"

#include "Wording.h"

#include <algorithm>
#include <iterator>
#include <utility>

using namespace std;

namespace {
	bool IsSame(const Read::Value &a, const Read::Value &b)
	{
		return a.isInRow == b.isInRow && a.name == b.name && a.number == b.number;
	}

	bool IsInRow(const Read::Value &value)
	{
		return value.isInRow;
	}

	bool IsOutsideRow(const Read::Value &value)
	{
		return !value.isInRow;
	}

	bool IsAbout(const Read::Value &value)
	{
		return value.isAbout;
	}

	bool IsBeside(const Read::Value &value)
	{
		return !value.isInRow && !value.isAbout && !value.isButton && !value.isQuiet;
	}

	bool IsElsewhere(const Read::Value &value)
	{
		return IsBeside(value) && !value.isOfRow;
	}

	vector<string> Texts(const vector<Read::Value> &values, bool (*is)(const Read::Value &))
	{
		vector<string> texts;
		for(const Read::Value &value : values)
			if(is(value))
				texts.push_back(value.text);
		return texts;
	}

	// Which of these are not among those that were seen. A text that stands there once more than before is new as well:
	// a question that is asked again.
	vector<Read::Value> New(const vector<Read::Value> &seen, const vector<Read::Value> &values,
		bool (*is)(const Read::Value &))
	{
		vector<string> known = Texts(seen, is);
		vector<Read::Value> found;
		for(const Read::Value &value : values)
		{
			const auto it = ranges::find(known, value.text);
			if(is(value) && it == known.end())
				found.push_back(value);
			else if(is(value))
				known.erase(it);
		}
		return found;
	}

	// The buttons that say something else than before.
	string ChangedButtons(const vector<Read::Thing> &before, const vector<Read::Thing> &now)
	{
		vector<string> changed;
		for(const Read::Thing &button : now)
			if(ranges::find(before, button.text, &Read::Thing::text) == before.end())
				changed.push_back(button.text);
		return Wording::Sentences(changed);
	}

	// What the game tells of a key in words: a text without a name that came up beside the list, or that went on under
	// what stood there. Of that only what is new.
	string Told(const vector<Read::Value> &before, const vector<Read::Value> &fresh)
	{
		vector<string> told;
		for(const Read::Value &value : fresh)
		{
			if(!value.name.empty() || value.isUnder || !IsElsewhere(value))
				continue;
			const auto it = ranges::find_if(before, [&value](const Read::Value &old) { return IsSame(old, value); });
			if(it == before.end())
				told.push_back(value.text);
			else if(value.text.starts_with(it->text + '\n'))
				told.push_back(value.text.substr(it->text.size() + 1));
		}
		return Wording::Sentences(told);
	}

	// What comes up by itself beside the row, if nothing went away for it. What lies under the screen tells its news
	// in another way.
	string Appeared(const vector<Read::Value> &before, const vector<Read::Value> &now)
	{
		const auto IsHere = [](const Read::Value &value) { return IsBeside(value) && !value.isUnder; };
		return New(now, before, IsHere).empty() ? Wording::Sentences(Texts(New(before, now, IsHere), IsHere)) : string();
	}
}



void Reader::Open(const string &screen)
{
	name = screen;
	isNew = true;
	asked.reset();
	wait = 2;
}



void Reader::Ask(const string &refusal)
{
	asked = refusal;
	wait = 2;
	isMoved = false;
}



void Reader::Move(bool isArrow)
{
	isMoved = true;
	this->isArrow = isArrow;
}



string Reader::Step(const Read &now, bool isAnswered)
{
	// Another page, or a list of the game: then ours begins anew. Under the title of a list that is empty nothing is said
	// that is not in it.
	if(now.isList || now.page != last.page || now.title != last.title)
		at.clear();
	if(now.page != last.page)
		kept.reset();
	if(!now.isList && !now.isText && now.title.empty() && !At(now) && !now.Things().empty())
		at = now.Things().front().name;
	// On the first picture of another page the game may not have chosen a row yet, so only what stands there twice counts.
	const State state = Now(now);
	const bool isSteady = exchange(last, state) == state;
	if(wait || !isSteady)
	{
		wait = max(0, wait - 1);
		return {};
	}

	Watch(now);
	const optional<Picture::Place> before = exchange(asideAt, nullopt);
	string text = News(now, state);
	if(text.empty())
		asideAt = before;
	// What is typed changes the answer and not the question: that is there again after each sign.
	if(now.input && asked)
	{
		if(!kept)
			Value(now, true);
		paragraph = 0;
		isFirst = true;
	}
	// If nothing else came of the key it may have changed a button: "Park All" to "Unpark All".
	if(text.empty() && asked)
		text = ChangedButtons(told.buttons, now.buttons);
	if(text.empty() && asked && !isAnswered)
		text = *asked;
	told = now;
	said = state;
	isNew = false;
	asked.reset();
	return text;
}



string Reader::Where(const Read &now)
{
	isKeptLast = false;
	asideAt.reset();
	const string chosen = Now(now).chosen;
	// Without a name it is known by what it asks, or if there is nothing to do by all that it tells.
	const string whole = Wording::Sentences(Texts(now.values, now.isText ? IsOutsideRow : IsAbout));
	vector<string> parts = {name.empty() ? whole : name, now.page, Wording::Together({now.title, now.count})};
	parts.insert(parts.end(), now.columns.begin(), now.columns.end());
	parts.push_back(chosen);
	parts.push_back(now.position);
	parts.insert(parts.end(), now.answers.begin(), now.answers.end());
	parts.insert(parts.end(), now.others.begin(), now.others.end());
	// Those of a dialog have no key. The others Help tells.
	for(const Read::Thing &button : now.buttons)
		if(!button.key && button.text != chosen)
			parts.push_back(button.text);
	return Wording::Sentences(parts);
}



string Reader::Go(const Read &now, bool isForward)
{
	const auto things = now.Things();
	if(things.empty())
		return {};
	auto it = ranges::find(things, at, &Read::Thing::name);
	if(it == things.end())
		it = things.begin();
	else if(it == (isForward ? prev(things.end()) : things.begin()))
		return {};
	else
		advance(it, isForward ? 1 : -1);
	at = it->name;
	isKeptLast = false;
	asideAt.reset();
	said.chosen = last.chosen = it->text;
	return it->text;
}



const Read::Thing *Reader::At(const Read &now) const
{
	const auto things = now.Things();
	const auto it = ranges::find(things, at, &Read::Thing::name);
	return it == things.end() ? nullptr : &*it;
}



string Reader::Value(const Read &now, bool isForward)
{
	const auto it = Kept(now.values);
	const bool isHere = it != now.values.end();
	// Its text may be another one by now, with fewer of them.
	const size_t last = isHere ? Wording::Paragraphs(it->text).size() - 1 : 0;
	paragraph = min(paragraph, last);
	if(exchange(isFirst, false) && isForward && isHere)
		return Paragraph(now);
	if(isForward && paragraph < last)
		++paragraph;
	else if(isForward)
	{
		const auto first = ranges::find(now.values, now.first, &Read::Value::name);
		const auto after = isHere ? next(it) : now.first.empty() || first == now.values.end() ? now.values.begin() : first;
		if(after == now.values.end())
			return {};
		kept = *after;
		paragraph = 0;
	}
	else if(!kept)
		return {};
	else if(paragraph)
		--paragraph;
	else if(!isHere || it == now.values.begin())
	{
		kept.reset();
		const State state = Now(now);
		return Wording::Sentences({state.chosen, state.button});
	}
	else
	{
		kept = *prev(it);
		paragraph = Wording::Paragraphs(kept->text).size() - 1;
	}
	return Paragraph(now);
}



const optional<Read::Value> &Reader::Staying() const
{
	return kept;
}



const Picture::Place *Reader::Place(const Read &now) const
{
	if(asideAt)
		return &*asideAt;
	const auto it = Kept(now.values);
	// Of what lies under the screen the pointer finds nothing.
	if(isKeptLast && it != now.values.end())
		return it->isUnder || it->explanation ? nullptr : &it->place;
	const Read::Thing *thing = At(now);
	return !now.thing.empty() ? &now.place : thing ? &thing->place : nullptr;
}



string Reader::Explanation(const Read &now) const
{
	if(asideAt)
		return {};
	const auto it = Kept(now.values);
	return isKeptLast && it != now.values.end() ? it->explanation.value_or(string()) : now.explanation;
}



bool Reader::IsBehind() const
{
	return !asideAt && isKeptLast && kept && kept->isOfRow;
}



Reader::State Reader::Now(const Read &now) const
{
	const Read::Thing *thing = At(now);
	return {now.page, now.title, !now.row.empty() || !thing ? now.row : thing->text, now.thing, now.button};
}



vector<Read::Value>::const_iterator Reader::Kept(const vector<Read::Value> &among) const
{
	return ranges::find_if(among, [this](const Read::Value &value) { return kept && IsSame(*kept, value); });
}



string Reader::Paragraph(const Read &now)
{
	isKeptLast = true;
	asideAt.reset();
	return Wording::Paragraphs(Kept(now.values)->text)[paragraph];
}



string Reader::News(const Read &now, const State &state)
{
	const bool isSameList = state.title == said.title || (!now.list.empty() && now.list == told.list);
	const bool isSamePage = state.page == said.page && isSameList;
	const bool isHere = isSamePage && !isNew;
	const string about = About(now);
	const bool isOther = state.thing != said.thing
		|| (isMoved && (state.chosen != said.chosen || now.position != told.position
			|| (isArrow && (now.place.x != told.place.x || now.place.y != told.place.y))));
	if(isOther)
		isMoved = false;
	vector<string> parts;
	// After what was said in a conversation come the answers, also if they are the same as before.
	if(!isHere || isOther || state.chosen != said.chosen || state.title != said.title
			|| (!about.empty() && !now.row.empty()))
	{
		isKeptLast = isKeptLast && state.chosen.empty();
		parts.push_back(isOther ? Other(now) : asked && isHere ? Changed(now) : state.chosen);
	}
	if(isNew || state.button != said.button)
		parts.push_back(state.button);
	parts.push_back(Beside(now, isOther, isSamePage));
	const string opening = Wording::Sentences({Heading(state, now.count), about});
	const string rest = Wording::Sentences(parts);
	return about.empty() || rest.empty() ? Wording::Sentences({opening, rest}) : opening + '\n' + rest;
}



string Reader::Heading(const State &state, const string &count) const
{
	vector<string> parts;
	if(isNew)
		parts.push_back(name);
	if(isNew || state.page != said.page)
		parts.push_back(state.page);
	if(isNew || state.title != said.title)
		parts.push_back(Wording::Together({state.title, count}));
	return Wording::Sentences(parts);
}



string Reader::About(const Read &now)
{
	// Without a name the screen is known by this text, so that is said each time when it comes on top.
	const bool isAll = isNew && name.empty();
	vector<Read::Value> fresh = New(isAll ? vector<Read::Value>() : told.values, now.values, IsAbout);
	// First in the story comes what the player has just answered.
	if(!isAll && !fresh.empty() && said.chosen.ends_with(fresh.front().text))
		fresh.erase(fresh.begin());
	if(fresh.empty())
		return {};
	kept = fresh.front();
	paragraph = 0;
	isFirst = true;
	isKeptLast = true;
	string about;
	for(const string &text : Texts(fresh, IsAbout))
	{
		if(!about.empty())
			about += '\n';
		about += text;
	}
	return about;
}



string Reader::Other(const Read &now)
{
	// The same one at another place, for a key has moved it; or another one with the same text.
	if(now.row == said.chosen && !now.position.empty())
		return Wording::Sentences({now.thing, now.position});
	if(!kept || now.thing.empty())
		return Now(now).chosen;
	const auto it = Kept(now.values);
	if(it == now.values.end())
		return now.thing;
	const bool isOutside = !it->isInRow && !it->isOfRow;
	const bool isAnswer = asked || isNew;
	// Where the game tells that it is not about the row, the values begin anew with those of this one.
	if(isOutside && !now.list.empty() && !isAnswer)
	{
		kept.reset();
		return now.row;
	}
	// What stands outside the row and is still the same tells nothing about it, nor does the story so far. And what a key
	// has changed there is said after the row.
	const auto before = Kept(told.values);
	if(it->isAbout || (IsElsewhere(*it) && isAnswer)
			|| (isOutside && before != told.values.end() && it->text == before->text))
		return now.row;
	isKeptLast = true;
	paragraph = 0;
	return Wording::Together({now.thing, it->text});
}



string Reader::Changed(const Read &now) const
{
	const string input = told.input.value_or(string());
	// Of what is typed or taken away one sign is said by itself, and any other change whole.
	if(now.input && now.input->starts_with(input) && now.input->size() == input.size() + 1)
		return now.sign;
	if(now.input && input.starts_with(*now.input) && input.size() == now.input->size() + 1)
		return told.sign;
	const vector<Read::Value> fresh = New(told.values, now.values, IsInRow);
	// What went away can only be heard from the whole.
	const bool isLess = ranges::any_of(told.values, [&now](const Read::Value &value) {
		return value.isInRow && ranges::none_of(now.values, [&value](const Read::Value &it) {
			return IsSame(it, value); }); });
	if(fresh.empty() || isLess)
		return Now(now).chosen;
	vector<string> parts = Texts(fresh, IsInRow);
	parts.insert(parts.begin(), now.thing);
	return Wording::Together(parts);
}



void Reader::Watch(const Read &now)
{
	if(asked || isNew || now.thing != said.thing)
		return;
	for(const Read::Value &value : now.values)
	{
		const auto before = ranges::find_if(told.values, [&value](const Read::Value &it) { return IsSame(it, value); });
		if(IsElsewhere(value) && !value.name.empty() && before != told.values.end() && before->text != value.text)
			++changes[value.name];
	}
}



string Reader::Beside(const Read &now, bool isOther, bool isSamePage)
{
	// What was typed in the field before this one the player knows.
	if(isOther && now.input)
		return {};
	// What comes with another row, page or title belongs to that. What a key has changed is said, and so is what has
	// changed while another screen lay over this one.
	const auto is = isOther ? IsElsewhere : IsBeside;
	if(!isSamePage || (isNew && told.values.empty()))
		return {};
	const bool isAnswer = asked || isNew;
	vector<string> parts;
	if(isAnswer)
	{
		vector<Read::Value> fresh = New(told.values, now.values, is);
		erase_if(fresh, [this](const Read::Value &value) {
			return changes.contains(value.name) && changes.at(value.name) > 1; });
		parts = Texts(fresh, is);
		// Then that is the answer, and of the rest only the value is said that was said last.
		if(const string answer = Told(told.values, fresh); !answer.empty())
		{
			const auto it = Kept(fresh);
			parts = {answer, it == fresh.end() || it->name.empty() ? string() : it->text};
		}
	}
	else if(!isOther)
		parts.push_back(Appeared(told.values, now.values));
	// A key that only moves can choose another article: one that no other ship has goes from the list with this one.
	const auto IsKnown = [this, isAnswer](const Read::Value &row) {
		return ranges::any_of(told.aside, [&row, isAnswer](const Read::Value &it) {
			return it.name == row.name && (!isAnswer || it.text == row.text); });
	};
	for(const Read::Value &row : now.aside)
		if(!IsKnown(row))
		{
			parts.push_back(row.text);
			asideAt = row.place;
		}
	return Wording::Sentences(parts);
}
