/* Help.cpp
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

#include "Help.h"

#include "../Command.h"
#include "../GameData.h"
#include "../Paragraphs.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <ranges>

using namespace std;

namespace {
	// Whether a title of this kind has one of these names. It can have several, with a comma between them.
	bool IsOf(const string &title, const string &kind, const vector<string> &names)
	{
		const string all = ", " + title.substr(min(kind.size(), title.size())) + ", ";
		return title.starts_with(kind) && ranges::any_of(names, [&all](const string &name) {
			return all.find(", " + name + ", ") != string::npos; });
	}

	// Whether it names a command of the game that has no key.
	bool HasGap(const string &line)
	{
		return ranges::adjacent_find(line, [](char a, char b) { return a == '"' && b == '"'; }) != line.end();
	}

	// The lines of keys.txt that stand under one of these names, and that hold now by the conditions of the game. Until
	// everything is loaded another thread is still reading them.
	vector<string> Lines(const string &kind, const vector<string> &names, const Wording::Words &words)
	{
		vector<string> lines;
		if(!GameData::IsLoaded())
			return lines;
		const map<string, Paragraphs> &all = GameData::HelpTemplates();
		for(const auto &[title, text] : all)
			if(IsOf(title, kind, names))
				for(const string &line : Wording::Paragraphs(Command::ReplaceNamesWithKeys(text.ToString())))
				{
					string plain = Wording::Named(Wording::Bare(line), words);
					erase(plain, '"');
					if(!HasGap(line) && !plain.empty() && ranges::find(lines, plain) == lines.end())
						lines.push_back(plain);
				}
		return lines;
	}

	// What is to be seen on the screen and has keys of its own: its page, its list, its buttons.
	vector<string> States(const Read &now)
	{
		vector<string> states = {now.page, now.list, now.input ? "typing" : now.isList ? "list"
			: now.Things().empty() ? "texts" : now.bars.empty() ? "buttons" : "bars"};
		for(const Read::Thing &button : now.buttons | views::filter(&Read::Thing::isActive))
			states.push_back(button.name);
		return states;
	}
}



string Help::Keys(vector<string> screens, const Read *now, const Wording::Words &words)
{
	vector<string> lines;
	if(now)
	{
		lines = now->uses;
		for(const Read::Thing &button : now->buttons)
			if(button.key && button.isActive)
				lines.push_back(button.text);
		const string screen = screens.front() + ' ';
		for(const string &state : States(*now))
		{
			screens.push_back(state);
			screens.push_back(screen + state);
		}
	}
	if(!now || !now->input)
		screens.emplace_back("reading");
	const vector<string> help = Lines("keys of help: ", screens, words);
	screens.emplace_back("whenever");
	ranges::copy(Lines("keys: ", screens, words), back_inserter(lines));
	ranges::copy(help, back_inserter(lines));
	string text;
	// The game begins every paragraph of its help with a tab as well.
	for(const string &line : lines)
		text += '\t' + line + '\n';
	return text;
}



string Help::Ways(const string &screen, const Wording::Words &words)
{
	return Wording::Sentences(Lines("keys of help: ", {screen, "whenever"}, words));
}
