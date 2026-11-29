/* AccessMissionHelper.cpp
Copyright (c) 2026 by the Endless Sky accessibility contributors

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

Endless Sky is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "AccessMissionHelper.h"

#include <vector>

using namespace std;

namespace {
	string Trim(const string &text)
	{
		size_t start = text.find_first_not_of(" \t");
		if(start == string::npos)
			return string();
		size_t end = text.find_last_not_of(" \t\r");
		return text.substr(start, end - start + 1);
	}

	bool StartsWith(const string &text, const string &prefix)
	{
		return text.compare(0, prefix.size(), prefix) == 0;
	}

	bool EndsWith(const string &text, const string &suffix)
	{
		return text.size() >= suffix.size() && text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
	}

	// Split a data line into tokens; quoted tokens keep their spaces.
	vector<string> Tokens(const string &line)
	{
		vector<string> tokens;
		size_t i = 0;
		while(i < line.size())
		{
			while(i < line.size() && (line[i] == ' ' || line[i] == '\t'))
				++i;
			if(i >= line.size())
				break;
			char quote = line[i];
			if(quote == '"' || quote == '`')
			{
				size_t end = line.find(quote, i + 1);
				if(end == string::npos)
					end = line.size();
				tokens.push_back(line.substr(i + 1, end - i - 1));
				i = end + 1;
			}
			else
			{
				size_t end = line.find_first_of(" \t", i);
				if(end == string::npos)
					end = line.size();
				tokens.push_back(line.substr(i, end - i));
				i = end;
			}
		}
		return tokens;
	}

	string Join(const vector<string> &items, size_t from, const string &separator = ", ")
	{
		string result;
		for(size_t i = from; i < items.size(); ++i)
			result += (result.empty() ? "" : separator) + items[i];
		return result;
	}

	string Operator(const string &op)
	{
		if(op == ">=")
			return "at least";
		if(op == "<=")
			return "at most";
		if(op == ">")
			return "more than";
		if(op == "<")
			return "less than";
		if(op == "==")
			return "equal to";
		if(op == "!=")
			return "not equal to";
		return op;
	}

	// A condition expression such as: "combat rating" >= 5.
	string Expression(const vector<string> &tokens)
	{
		if(tokens.size() >= 3 && tokens[0] == "random" && tokens[1] == "<")
			return tokens[2] + " percent chance";
		if(tokens.size() == 3)
			return AccessMissionHelper::ConditionName(tokens[0]) + " " + Operator(tokens[1]) + " " + tokens[2];
		string text;
		for(const string &token : tokens)
			text += (text.empty() ? "" : " ") + Operator(token);
		return text;
	}

	// Plain words for one line of the data syntax, or an empty string to keep it.
	string Line(const string &raw, int depth, bool &inSource)
	{
		string line = Trim(raw);
		if(line.empty())
			return string();
		// The header: data\folder\file.txt | mission "Name"
		size_t bar = line.find(" | mission ");
		if(bar != string::npos)
		{
			vector<string> tokens = Tokens(line.substr(bar + 3));
			string file = line.substr(0, bar);
			size_t slash = file.find_last_of("\\/");
			if(slash != string::npos)
				file = file.substr(slash + 1);
			if(EndsWith(file, ".txt"))
				file.resize(file.size() - 4);
			return "Mission: " + (tokens.size() > 1 ? tokens[1] : string()) + ". In the file " + file + ".";
		}
		if(StartsWith(line, "starts at:"))
		{
			static const vector<pair<string, string>> PLACES = {
				{"spaceport", "in the spaceport"}, {"landing", "when you land"},
				{"entering", "when you enter the system"}, {"boarding", "when you board a ship"},
				{"assisting", "when you assist a ship"}, {"job", "on the job board"},
				{"departure", "when you depart"}, {"shipyard", "in the shipyard"},
				{"outfitter", "in the outfitter"}};
			string place = Trim(line.substr(10));
			for(const auto &[word, words] : PLACES)
				if(place == word)
					return "Starts " + words + ".";
			return "Starts at: " + place + ".";
		}
		vector<string> tokens = Tokens(line);
		if(tokens.empty())
			return string();
		const string &key = tokens[0];
		if(depth <= 1)
			inSource = false;
		string text;
		if(key == "source")
		{
			inSource = true;
			text = tokens.size() > 1 ? "Offered on the planet " + tokens[1] : "Where it is offered:";
		}
		else if(key == "to" && tokens.size() > 1)
		{
			inSource = false;
			if(tokens[1] == "offer")
				text = "Conditions for it to be offered:";
			else if(tokens[1] == "accept")
				text = "Conditions to accept it:";
			else if(tokens[1] == "complete")
				text = "Conditions to complete it:";
			else if(tokens[1] == "fail")
				text = "It fails if:";
			else
				text = "Conditions to " + tokens[1] + ":";
		}
		else if(key == "passengers" && tokens.size() > 1)
			text = "Needs " + (tokens.size() > 2 ? tokens[1] + " to " + tokens[2] : tokens[1])
				+ (tokens.size() == 2 && tokens[1] == "1" ? " free bunk" : " free bunks");
		else if(key == "cargo" && tokens.size() > 2)
			text = "Needs cargo space for " + (tokens.size() > 3 ? tokens[2] + " to " + tokens[3] : tokens[2])
				+ " tons of " + tokens[1];
		else if(key == "government" && tokens.size() > 1)
			text = "of the government " + Join(tokens, 1, " or ");
		else if(key == "near" && tokens.size() > 1)
		{
			if(tokens.size() > 3)
				text = "between " + tokens[2] + " and " + tokens[3] + " jumps from the system " + tokens[1];
			else if(tokens.size() > 2)
				text = "within " + tokens[2] + (tokens[2] == "1" ? " jump" : " jumps") + " of the system " + tokens[1];
			else
				text = "near the system " + tokens[1];
		}
		else if(key == "system" && tokens.size() > 1)
			text = "in the system " + Join(tokens, 1, " or ");
		else if(key == "planet" && tokens.size() > 1)
			text = "the planet " + Join(tokens, 1, " or ");
		else if(key == "attributes" && tokens.size() > 1)
			text = "with the planet attribute " + Join(tokens, 1, " or ");
		else if(key == "category" && tokens.size() > 1)
			text = "category " + Join(tokens, 1);
		else if(key == "has" && tokens.size() > 1)
			text = (depth == 0 ? "You have: " : "has ") + AccessMissionHelper::ConditionName(tokens[1]);
		else if(key == "not" && tokens.size() > 1)
			text = inSource ? "not " + Join(tokens, 1) : "does not have " + AccessMissionHelper::ConditionName(tokens[1]);
		else if(key == "not")
			text = "none of these:";
		else if(key == "or")
			text = "one of these:";
		else if(key == "and")
			text = "all of these:";
		else if(key == "never")
			text = "never offered";
		else
			text = Expression(tokens);
		// Conditions nested inside "one of" or "all of" groups say how deep they are.
		if(depth >= 3)
			text = "level " + to_string(depth - 1) + ", " + text;
		if(!text.empty() && text.back() != ':' && text.back() != '.')
			text += ".";
		if(!text.empty())
			text[0] = static_cast<char>(toupper(static_cast<unsigned char>(text[0])));
		return text;
	}
}



bool AccessMissionHelper::IsHelperText(const string &paragraph)
{
	if(paragraph.find(" | mission \"") != string::npos)
		return true;
	string line = Trim(paragraph.substr(0, paragraph.find('\n')));
	// The "You have the following..." part: one condition per paragraph.
	return (StartsWith(line, "has \"") || StartsWith(line, "not \"")) && line.find('\n') == string::npos
		&& EndsWith(line, "\"");
}



string AccessMissionHelper::Readable(const string &paragraph)
{
	if(!IsHelperText(paragraph))
		return paragraph;
	string result;
	bool inSource = false;
	size_t start = 0;
	while(start <= paragraph.size())
	{
		size_t end = paragraph.find('\n', start);
		if(end == string::npos)
			end = paragraph.size();
		string raw = paragraph.substr(start, end - start);
		int depth = 0;
		while(depth < static_cast<int>(raw.size()) && raw[static_cast<size_t>(depth)] == '\t')
			++depth;
		string line = Line(raw, depth, inSource);
		if(line.empty())
			line = Trim(raw);
		if(!line.empty())
			result += (result.empty() ? "" : "\n") + line;
		start = end + 1;
	}
	return result;
}



string AccessMissionHelper::ConditionName(const string &condition)
{
	static const vector<pair<string, string>> SUFFIXES = {
		{": done", "done"}, {": offered", "offered"}, {": active", "active"},
		{": failed", "failed"}, {": declined", "declined"}, {": aborted", "aborted"}};
	for(const auto &[suffix, word] : SUFFIXES)
		if(EndsWith(condition, suffix))
			return "mission " + condition.substr(0, condition.size() - suffix.size()) + " " + word;
	static const vector<pair<string, string>> PREFIXES = {
		{"event: ", "event "}, {"visited system: ", "visited the system "},
		{"visited planet: ", "visited the planet "}, {"license: ", "license "},
		{"reputation: ", "reputation with "}, {"ship model: ", "a ship model "},
		{"outfit (cargo): ", "in cargo: "}, {"outfit (installed): ", "installed: "},
		{"outfit (flagship installed): ", "installed on the flagship: "}, {"outfit: ", "outfit "},
		{"entered system by: ", "entered the system by "}};
	for(const auto &[prefix, words] : PREFIXES)
		if(StartsWith(condition, prefix))
			return words + condition.substr(prefix.size());
	return condition;
}
