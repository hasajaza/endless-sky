/* Wording.cpp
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

#include "Wording.h"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <ranges>
#include <utility>

using namespace std;

namespace {
	bool IsOneNumber(const string &text)
	{
		return ranges::any_of(text, [](unsigned char c) { return isdigit(c); })
			&& none_of(text.begin(), prev(text.end()), [](unsigned char c) { return isalpha(c) || isspace(c); });
	}

	string Sign(const string &sign, const Wording::Words &words)
	{
		const string name = words("sign" + sign, {});
		return name.empty() ? sign : name;
	}
}



bool Wording::IsNumber(const string &text)
{
	const size_t first = text.find(' ');
	const size_t last = text.rfind(' ');
	return first != string::npos && last == first + 2
		? IsOneNumber(text.substr(0, first)) && IsOneNumber(text.substr(last + 1)) : IsOneNumber(text);
}



string Wording::Bare(const string &line)
{
	string bare;
	for(const char c : line)
	{
		const bool isSpace = isspace(static_cast<unsigned char>(c));
		if(c != '_' && !(isSpace && (bare.empty() || bare.ends_with(' '))))
			bare += isSpace ? ' ' : c;
	}
	if(bare.ends_with(' '))
		bare.pop_back();
	return bare;
}



string Wording::Plain(const string &text)
{
	vector<string> lines = Paragraphs(text);
	const auto IsBlank = [](const string &line) { return Bare(line).empty(); };
	while(!lines.empty() && IsBlank(lines.back()))
		lines.pop_back();
	lines.erase(lines.begin(), ranges::find_if_not(lines, IsBlank));
	const bool hasBlank = ranges::any_of(lines, IsBlank);

	string plain;
	bool isAfterBlank = false;
	for(const string &line : lines)
	{
		const string bare = Bare(line);
		const bool isParagraph = !plain.empty()
			&& (exchange(isAfterBlank, bare.empty()) || !hasBlank || line.starts_with('\t'));
		if(bare.empty())
			continue;
		if(islower(static_cast<unsigned char>(line.front())) && !plain.empty())
			plain += ' ' + bare;
		else if(isParagraph)
			plain += '\n' + bare;
		else
			plain = Sentences({plain, bare});
	}
	return plain;
}



vector<string> Wording::Paragraphs(const string &plain)
{
	vector<string> lines;
	for(const auto &line : views::split(plain, '\n'))
		lines.emplace_back(line.begin(), line.end());
	return lines;
}



string Wording::Named(string text, const Words &words)
{
	for(size_t start = text.find('"'); start != string::npos; start = text.find('"', start + 1))
		if(start + 2 < text.size() && text[start + 2] == '"')
			text.replace(start + 1, 1, Sign(text.substr(start + 1, 1), words));
	return ranges::any_of(text, [](unsigned char c) { return isalnum(c); }) ? text : Sign(text, words);
}



string Wording::Sentences(const vector<string> &parts)
{
	string text;
	for(const string &part : parts)
	{
		// The end of a sentence may stand before a quote or a bracket.
		const auto backwards = text | views::reverse;
		const auto last = ranges::find_if(backwards, [](char c) { return c != '"' && c != ')'; });
		const char end = last == backwards.end() ? ' ' : *last;
		if(!text.empty() && !part.empty())
			text += end == '.' || end == ',' || end == ':' || end == '?' || end == '!' ? " " : ". ";
		text += part;
	}
	return text;
}



string Wording::Together(const vector<string> &parts)
{
	string text;
	for(const string &part : parts)
	{
		if(!text.empty() && !part.empty())
			text += text.ends_with(':') ? " " : ", ";
		text += part;
	}
	return text;
}
