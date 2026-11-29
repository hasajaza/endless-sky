/* AccessMissionHelper.h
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

#pragma once

#include <string>



// The "mission helper" plugins (for the base game and for the Midnight plugins)
// show each mission's offer conditions in a conversation, written in the game's
// data-file syntax, where the indentation carries the meaning. This turns such
// a paragraph into plain sentences, one per line; other text is left alone.
namespace AccessMissionHelper {
	// True if the paragraph looks like a mission helper page or condition line.
	bool IsHelperText(const std::string &paragraph);
	// The paragraph in plain words, one line per condition.
	std::string Readable(const std::string &paragraph);
	// A condition name in plain words ("Some Mission: done" becomes
	// "mission Some Mission done").
	std::string ConditionName(const std::string &condition);
}
