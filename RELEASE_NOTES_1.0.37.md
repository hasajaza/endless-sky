Endless Sky Accessible 1.0.37, for Endless Sky 0.11.4 on Windows 10 and 11.

Unofficial screen reader accessibility mod. Not made or endorsed by the Endless Sky developers. Developed with AI assistance (Claude, by Anthropic).

Requirements: Endless Sky 0.11.4 (free), from Steam or the official GitHub download (EndlessSky-win64-v0.11.4.zip), and a screen reader (NVDA or JAWS) or Windows speech.

Install: download EndlessSky_Access_1.0.37.zip below, extract it, run Install.bat, then start "Endless Sky Accessible" from the desktop shortcut. Start with docs/GETTING_STARTED.txt.

Highlights:
- Every screen spoken, with F2 describing the screen and reading its keys one at a time.
- Map: Left and Right choose mission destinations and nearby systems, Enter plans the route, Up and Down give trade prices.
- Hints after take-off and arrival say what to do next; the game pauses on arrival (Control+P toggles).
- Shipyard and outfitter: Space reads values one at a time with comparison, A reads all.
- Warnings for jumps without a route and for low fuel; ship chatter can be muted (Control+F9).
- Fleet formations: Shift+G speaks each formation and its shape; Control+F gives each escort's formation.
- Map: W plans a route through all mission destinations; Shift+Enter adds a stop; missions say when one is on the way to another.
- Control+Shift+R lists your reputation with each known government.
- Outfitter and shipyard maps: Left and Right list only reachable systems selling the chosen item; R sorts nearest or farthest first.
- Fixed: R sorting on the galaxy map now works on Windows.
- Key presses are recorded in the speech log for bug reports.
- The startup announcement says the mod version.
- Galaxy map: R sorts systems by the chosen trade good's price (cheapest or most expensive first).
- Text fields can be edited with Left, Right, Home, End, Backspace and Delete (names, ship names, amounts).
- Fixed a crash on the preferences plugins page when no plugins are installed.
- Route progress for any planned route (Control+D and on arrival); plugin states read on the preferences plugins page.
- Mission helper plugins (base game and Midnight) read in plain words; conversation review starts with the latest text.
- Logbook entries readable with Control+Down; outfitter and shipyard maps say where the chosen item is sold; clearer player info review.
- Combat aim cues (Control+Shift+B): a tick on the side to turn toward, a chirp when your guns are lined up on the enemy target. Parking keys in player info are spoken.
- Ship info by keyboard: Tab chooses cargo to jettison with C; W and Space move weapons between hardpoints. Control+Shift+A clears the escort selection (then Control+digit empties a group).
- Escort groups by keyboard: Shift+N targets an escort, Control+Shift+N adds it to the selection, Control+digit saves the group, the digit selects it; all spoken.
- Speed and heading: Control+O starts with the speed; the heading is spoken while you turn, plus "Full speed" and "Stopped" (Control+Shift+O turns these off). Shift+Down stops the ship.

If the game hangs while loading or crashes after a few minutes on a laptop with integrated graphics, see docs/TROUBLESHOOTING.md (the "Reduce large graphics" preference usually fixes it).

The full list of changes is in docs/CHANGELOG.md. Source code: the accessibility branch of this repository.
