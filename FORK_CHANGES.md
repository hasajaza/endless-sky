# What this fork changes

On top of [hasajaza/endless-sky](https://github.com/hasajaza/endless-sky) 1.0.39 (028d1c99), branch `access`. Newest first, one entry per
commit; without a number, it is the commit that added the entry. Take the merge (7f04dfa1) first, the rest was made on it. Made with
the help of an AI assistant.

**mod**: the accessibility layer. **game**: a fault of the game itself. **tool**: nothing changes for a player.

## 28 December 2026

- **tool**: What the layer keeps of the screen that it told last it keeps once.
- **game**: If you fly a fighter or a drone, it picks up a box that you send it to. As a ship that belongs in a bay it let go of it each time.
- **game**: When a route is gone, the planet at its end is no longer where your ship would land.
- **mod**: A target that lands is "out of sight" wherever that is told; the comma still named it as if it were there. The warnings that your ship is overheated or cloaked, and that a ship cannot jump, no longer depend on their own words, so that no translation can silence one.
- **tool**: Four names that the program looks for on the screen, such as "legend", no longer stand among the sentences to translate, where another word for them broke the maps.
- **tool**: The keys of our own on the maps of the shops stand in the layer, and no longer in the files of the game. With Control or Alt they are other keys there, as on the star map.
- **game**: During a jump the keys of the map for the route, Tab and Delete, go on from the system where the jump goes, and no longer from the one that you leave; a route that began there was dropped on arrival. Enter on a planet in the system that you leave plans the way back, where it only said "Land on".
- **mod**: Without a screen reader the mouse works on every screen as in the game. The game was not told where it moved, so that no speech is disturbed; then a click could choose another ship than the one under it, and the wheel did nothing in the logbook. To fold a category on the maps of the shops with the mouse no longer selects another article, and the picture of the star map opens where the list of places begins.
- **mod**: On the map a mission to a system that the game has closed no longer stops the game; some plugins have those. A wormhole of which you do not know where it leads no longer tells prices, for they were those of the system where it is.
- **game**: A message that names keys can no longer spoil the list of keys when the game makes two of them at the same moment.
- **mod**: A key right after the one that closed a screen, within the same frame, is for the screen under it. Enter could press a button there that you had chosen on the closed one.
- **mod**: Beside a ship or an outfit that you compare with, the period goes past all that only the other one has. With two values of the same name there, such as two licenses, it stayed on the first for good.
- **mod**: When the last enemy, box or whatever you were going through in flight is gone, the arrows go on to what else is there. They stayed silent until you asked for another kind.
- **game**: Your own ship fires at whom you ordered it to attack, also if that is no enemy, and goes on firing at an enemy if you target a friend meanwhile. Enter on a friend no longer ends the attack, nor the mining of an asteroid.
- **game**: Your own ship goes on holding its fire when a click of the mouse ends the order that it follows.
- **game**: Whenever an order or the autopilot no longer steers your ship and you do not either, it comes to a stop. It still drifted on after a key that came to nothing, such as B without a ship to board or J without the fuel, after boarding, and where it had no fuel to fly on to the system that you sent it to. A scan is over when you target another ship; it never ended.
- **game**: With Shift and J held down a jump that fails says so once; it tried and said so again some sixty times a second.
- **mod**: For a system to which no way is known the map leads to the nearest one that you have not been to yet, for only there can you find a way on. It could name one where you had been, or where you were, and then you did not get any farther.
- **mod**: What the game tells new players about the map, the main menu and the help is said at the first take-off, and no longer at every arrival in the first four days, 70 words each time. The help window that opens there tells the same.
- **game**: The button to park ships in the shipyard says "Park" as long as one of the chosen ships can be parked, for that is what it then does; it said "Unpark" as soon as one of them was parked.
- **game**: The game's master of 27 December 2026 (deda87c9) merged in, five commits. The shipyard has a button now to park your ships, and says why parking or selling does nothing. That an installed game had no controls the game has mended itself.
- **mod**: Two documents for players take the place of the older ones: how to play with a screen reader, and the keys of every screen. The second is made from the data of the game itself, and a commit that leaves it behind is refused.
- **tool**: The installer, the scripts to build on another computer and the documents about these are gone. The installer looked for the game that it was laid over; this fork is the whole game, so it only has to be unpacked.
- **mod**: That your ship is cloaked is said, and that it no longer is, for without fuel or energy it loses that by itself and no message told so. Of any ship in flight is said now that it is overheated, out of energy, burning and so on, not only of yours and of your target.
- **mod**: In flight a planet says whose it is if it does not belong to who has the system, and whether it is hostile to you or pays you tribute: "Echo, moon, Quarg, 280 north-west". Its label in space and the radar showed that. On the map "Uninhabited" is no longer said beside "no spaceport".
- **game**: The question before you delete a pilot names the pilot also if it is locked; there stood nothing between the quotes. And G no longer opens the game rules of a locked pilot, for which there is no button.
- **mod**: Every controls profile has the keys that read the game to you, also those of the game and one that you made before. Where one of these keys has another use in your profile it is a second one: with the arrows for steering, End and Home go through the things around you and Page Down and Page Up to another kind. Before, only the profile "Screen reader (WASD)" had them.
- **game**: In the outfitter the button at U is always called "Uninstall". With an outfit in your hold and none of it on your ship it was called "Unload", and only said that you have none to uninstall.
- **game**: F1 in the shipyard gives its help again; it did nothing there with one ship.
- **game**: The Enter key is called "Enter" everywhere, as in the texts of the game itself; where the game fills in the key of a command it was "Return".
- **mod**: The period and the comma go through a help window of the game one paragraph at a time; under its title all of it was one text.
- **mod**: The help windows that open at your first visit to a screen, and the explanations of the controls, say what to do with the keys; they told you to click, to drag and to use the scroll wheel. The longest are up to a third shorter, for the buttons say their keys themselves; the help of the shops named some that do something else by now. The shipyard tells how to compare ships, and the list of the keys that Plus with Shift buys or hires five at once.
- **mod**: Shift with Enter in flight sends the ships that get your orders to what you went to: they attack it, mine it, pick it up, follow it or fly there. Your target stays what it is, unless your own ship goes along to attack. Only the right button of the mouse could.
- **mod**: Shift with the key for the next secondary weapon chooses the one that the period said last beside the others, or no longer, so that you can fire some of them at once. Only the mouse could.
- **game**: An order to your whole fleet goes to all of it, also if some of the ships have it already. Your own ship, as the first of them, lost it: it stopped fighting when you sent the others after the same enemy.
- **game**: Your own ship attacks what the whole fleet is sent to attack, also if that was not your target; it flew off by itself, even to another system. It did so too when you selected a friend while it attacked; now it keeps at the enemy, but holds its fire until that is your target again.
- **game**: Left and Right change a setting with a number one step down or up, such as the zoom; Enter only goes up and then round, and the way down needed the wheel of a mouse.
- **mod**: In the player information R sorts your ships by the value that you heard last, such as shields or crew, and once more the other way round. Only the mouse could, with a click on the name of a column.
- **game**: Sorting your ships keeps all of the chosen ones chosen; with your flagship among them it lost some.
- **mod**: In the shops Q asks how many to buy, sell or install at once, and A chooses all ships that are the same as this one. The quote on a button says for which of the chosen ships it works, if there are more. Only the mouse could.
- **game**: In the shops the quantity that you chose stays after Shift, Control or Alt; each time that one of them was released it became 1 again.
- **mod**: Control with F1 says every key and combination that does something at this moment, on every screen and in flight, one below the other in a window of the game. The semicolon says only where you are and what is chosen, and ends with how to ask for the keys: "Help, F1. Keyboard help, Control F1".

## 27 December 2026

- **game**: The loading screen says "Loading" and how far it is; there was only a circle that fills, and with many plugins that takes a minute.
- **mod**: The review list is gone, for the arrows, the comma and the period reach everything on every screen. So Control with the arrows chooses several of your ships again, as in the game, and F4 to F9 are free. Gone with it is what was left of the layer that this fork began with: its version, said at the start, its file with keys, and the report that it wrote when the game crashed.
- **mod**: The job board says of a job whether it lies on the route that you planned, and puts those first together with the ones that go along with a mission; the order goes along with the route.
- **mod**: On the job board your stories, the missions that the game offers only once, stand apart from the jobs you took.
- **game**: F in the logbook shows only the entries with a word in them, such as the name of a people, to follow one story through the months; without a word it shows all of them again. It searched for a system on the map beside it.
- **mod**: W on the star map minds the deadlines of your missions, comes to the stops of each before its end, and names those that there is no time for on that route, and the planets that ask for you right here. It went each time to the nearest.
- **mod**: The job board goes as the star map does: Up and Down go through the jobs and then your own missions, Page Down goes from the one to the other, Right goes to where a job has to stop and into the system that it leads to, and Enter sends your ship there. A job is its name, the payment, how far it is and how much time there is, some ten
  words in place of fifty; the period says the rest, also with which of your missions it lies together. In place of the review list there, F2, Shift+F2 and Control+M.
- **mod**: On the job board R puts the jobs in the order of what you heard last, payment, distance or lying together with your missions, V chooses which come last, and F finds a job by its name, and no longer a system. The first two only the mouse could. Jobs that you cannot take come last from the start.
- **mod**: Why you cannot take a job is said as it is: "too little space", or "unavailable" if you lack something else, such as a cell for a prisoner; on the star map too. An illegal job, which is only red, is said to be so. How much time a job leaves counts the trip before you take it.
- **game**: The map of missions opened in flight tells how much room your ships have; it said "0 tons" and "0 bunks".
- **tool**: What a mission asks has a file of its own, apart from the places of the map. Nothing changes for a player.
- **tool**: What all maps of the game have in common has a base class now, for the job board to use. Nothing changes for a player.

## 26 December 2026

- **mod**: The maps of ships and outfits go as the star map does: Up and Down go through the articles and Page Down to the next kind, Right goes to the places where the article is for sale, where you mined it and where you keep it, and Enter sends your ship there, or from the article to the nearest. The period says where it is and then all its values. In place of the list of sellers on Left and Right, R, and Control+Shift+S.
- **mod**: On those maps a mineral that you mined somewhere no longer counts as for sale there, and what you keep where it is for sale is said as both.
- **mod**: On those maps V lists only what the chosen system sells or what you keep there, C says each value beside that of the article where you pressed it, and Home chooses no article, for the places of every shop. Only the mouse could; and the arrows no longer end a comparison.
- **game**: With many plugins the maps of shipyards and outfitters answer quickly: for every article and every system the stock of each shop was put together anew, each frame, and with 349 plugins a click on a system with outfitters took seconds.
- **game**: The maps of shipyards and outfitters explain the attributes of the selected article under the mouse, as the shops do.
- **game**: On the maps of shipyards and outfitters the arrows go on from the selected article after a click in the legend made the list longer or shorter; they went on from another one. If it is gone from the list, the nearest one is selected.
- **game**: The map of outfitters counts all units that you have in storage in a system; it left out those on a planet that comes after one where the outfit is for sale.
- **mod**: Going through the places of the star map is a part of its own now, for the other maps to use. Nothing changes for a player.
- **mod**: The star map is a tree to walk through: Up and Down go through the places, first those where your missions lead, then your route, every system, where jobs lead and the governments, and Page Down goes to the next of these. Right goes into a system, to its planets and its exits, and Left out again. The arrows only look; Enter
  sends your ship there, and lands it on a planet, or where nothing else is left of a mission. In place of the five ways there were to choose a system, W and R for missions and prices, and Control+Shift+R.
- **mod**: On the map the period says in words all that it can be coloured by, "danger: low", "friendly", "Plastic 520, high, +98", and also the region, your ships, your stored outfits and the stars. That value stays while you go on, the quote gives its legend, and R puts the systems in its order.
- **mod**: E sends your ships to the system or planet where you are on the map, which only the mouse could; and it is said who goes, when you take that back with C, and when Find finds nothing.
- **mod**: The route says the first mission on the way, "Mission on the way: Alioth, jumps: 2", in flight behind the semicolon as well. A ship of yours that you sent to another system from the map no longer has the game paused at each arrival on its way.
- **game**: Find on the map shows the planet that it finds also if its name does not begin with what was typed, and no longer the one that was chosen before.
- **mod**: The tones are gone, those of the beacon, of aiming, of weapon range and of the end of a list, and with them the spoken heading and speed while you steer by hand: your ship flies, aims and fires on orders, and the arrows and the period say in text where everything is. Control+F10, Control+B, Control+Shift+B and Control+Shift+O are free,
  so in the shops Control+B buys twenty at a time again. That "Reverse" does not brake is said by the explanation of that key, no longer at its first use.
- **mod**: A key that fires or scans says why nothing comes of it: no weapon or scanner for it, no ammunition or energy, a launcher that still loads, no target, or one that is out of range or out of sight. In place of "Target in weapons range." and "Target out of range.", which came by themselves again and again in a fight.
- **mod**: O sends your ships to your target to scan it, the order of the game that had no key; before, you had to steer there by hand.
- **game**: That order does nothing for a ship that is scanned already; it said "scanning" and broke off a landing or a jump.
- **mod**: The arrows in flight go through all ships that fly along, also those in another system or in the bay of another ship, and say of each what is wrong with it, what it does on your orders and its formation: "Wing, Shuttle, shields 40%, holding position, chosen, 300 north". In place of Control+F. Among the exits a wormhole comes first.
- **mod**: Enter on one of your ships gives it your orders alone, and once more gives them to the whole fleet again; with Shift it comes to those that get them, or goes. Your target stays what it is, and the semicolon says who gets them. In place of Control+Shift+N and Control+Shift+A.
- **mod**: Of a target that flies along with you the period tells the energy, the heat and the fuel as well, without a scanner.
- **game**: A digit that chooses a group of ships leaves your target, unless that is one of your own ships; so you can choose the enemy first and then who is to fight it. Ships that are parked or lost are not chosen, nor is one any longer that was lost in the bay of another.
- **game**: After a wormhole that you sent it to your ship comes to a stop, and no longer flies on to land where a mission is. "Disengaging autopilot." is not said when you send on a ship that is coming to a stop.
- **mod**: On arrival the game pauses only where something asks for you, and says what: a mission here, enemies, or a ship that a mission is about; and where your ship does not go on by itself. A route of many jumps is one key now. A bounty that is not won yet no longer sends you back to
  who pays for it. In place of Control+P, Control+Shift+P and the advice at every arrival.
- **mod**: In flight the semicolon says where you are, what asks for you there, your route with how far the fuel goes along it, where there is fuel if you have too little, and which keys are of use now. In place of Control+L, Control+D and F2 there.
- **game**: The explanations of the controls name the Shift key; they had `<shift>`, which a screen reader reads as "less shift greater".
- **game**: Your ship comes to a stop where its route ends, or where it has not the fuel for the next jump of it; it drifted on at the speed that it had.
- **game**: A route that leads nowhere any more, such as after a wormhole that was not part of it, says that it is gone: "Your route is gone: Sol." It vanished without a word.
- **mod**: Said now: that your ship has come to a stop, "Stopped.", also where you sent it, that the asteroid you mine breaks, and that your target lands. "Boarding Quicksilver." is said whatever else is, and Enter no longer says "Disengaging autopilot." when it sends your ship somewhere else.
- **game**: Your own ship comes to a stop when the order that it follows is done or taken back, or when the ship that it was to board can no longer be boarded; it drifted on at the speed it had. Its order to pick up is done when there is nothing more that it can pick up, and it
  says so; it went on for ever. Your other ships keep theirs, as before.
- **game**: A ship that stops really comes to a stop. Now and then a speed too small to see was left, and then the autopilot stayed on for ever.
- **game**: A click with the other mouse button on an asteroid sends your own ship along to mine it, as such a click on a ship does; it took back the order that it gave.
- **game**: A hit just before landing is no longer shown once more at take-off.
- **mod**: What other ships say to nobody in particular is a setting of the game, "Chatter of other ships", and off at first: then it goes only to the message log. Who asks for your help, answers you or is attacked by you is always heard. In place of Control+F9.
- **mod**: Every message that the game shows is said, each time that it shows it; a long one fell silent after the second time. How much is said is no longer a setting, so Control+F11 is gone. A jump without a route, also of the whole fleet, and what a formation looks like are told in the messages of the game itself.

## 25 December 2026

- **game**: A ship of yours that is lost to corrosion, fire or its own heat has the same message as one that is shot down; there was none.
- **mod**: What the game only shows in flight is said when it begins, and again only after it was gone for five seconds: that your ship is hit, "Hit, shields 92%.", or disabled, burning, ionized and so on; how low the shields and the hull are; who
  attacks you; missiles that are locked on you, dangerous and nuclear ones by name and again while they come; that a ship you fight is disabled or destroyed, or your target cloaks or jumps away; and who cannot jump along, or keeps the fleet waiting.
  In place of the tones for a hit and of the alerts there were, which left out most of this.
- **mod**: When you have died in flight you hear so, and which key leads to the main menu.
- **mod**: What sparks on a ship tell, such as that it is ionized, stands behind its hull, and a turret that points where it cannot fire is a value too.
- **mod**: How far a scan of your target has come is behind the period, and that it is out of range: "cargo scan 40%". That somebody begins to scan you is said, and so are the other messages of the lowest category, such as that
  your ship has not enough crew; they came only with the most talkative setting.
- **mod**: In flight the period and the comma go through the state of your target and of your ship, one value at a time: the shields and the hull of both first, then energy, heat, fuel with the jumps that are left, the ammunition of each
  secondary weapon and which one is chosen, speed, heading, cargo, what your scanners tell, and where you are; the comma as the first key says the target, with where it is now. The apostrophe says what the game explains of it. In place of Control+S, T, G, O and K, and of the review list in flight;
  so in the shops Control+S sells twenty at a time again, as in the game.
- **mod**: On a planet the state of your ship is behind the period as well, and the credits are said in full: above a million the display shortens them, so what a small sale brought was not heard.
- **mod**: A secondary weapon that you choose is said shorter, "Meteor Missile Launcher, 24", and so is one whose ammunition has run out.
- **mod**: Enter on an asteroid mines it from beginning to end, also one that is out of range of your scanner: your ship flies there, fires at it and picks up what comes out. What it is you hear once your scanner reaches it.
  Without a scanner that works, or a weapon for it, Enter says so.
- **game**: The key for the nearest asteroid takes the nearest one at once, and says why it finds none: there is none within range, or you have no working asteroid scanner. It could take another, or do nothing.
- **mod**: Who gets your orders to the fleet is said in the same words whenever that changes, also by a digit or by losing a ship: "Orders to Aunt's Phoenix." A group that you store is said once.
- **mod**: A key in flight that does nothing says so: "Nothing changes here." What goes without a word of the game is said: "Boarding Quicksilver.", "Landing on Luna.", "Zoom 71 percent."
- **mod**: Of a ship that you choose in flight is said whether it is an enemy, disabled or yours.
- **mod**: "No target." is no longer said when you board the ship that was your target.
- **tool**: What the layer does in flight has a file of its own.
- **mod**: An order to attack ends when you choose another ship with Enter, as it does with a click.
- **mod**: In flight Enter sends your ship to what you heard last, and there it does what fits: it lands, jumps, attacks, boards or picks up; a friend is hailed, and one of your own ships gets your orders to the fleet from
  then on. The other ships, and those that you had chosen for orders, are left as they are.
- **mod**: "Control ship with orders" and "Automatic firing" are on in a new installation, for Enter needs them. Who has them off hears that.
- **mod**: The system for the next jump is said once, in the same words as the other exits.
- **game**: An order to your own ship alone is told of "your flagship", no longer of "the selected escort".
- **mod**: In flight the arrows go through what is around you: up and down the things of one kind, nearest first, left and right to another kind. "Enemies, 2. Quicksilver, Sparrow, Pirate, 700 north." Asteroids, and what
  drifts around, are there as far as you could see or scan them. In place of the review list in flight, Control+N and Control+H.
- **mod**: What the game's own keys choose in flight is said in the same words, and the arrows go on from there.
- **mod**: The items of the review list no longer change with time.
- **mod**: On a screen of buttons it is said as well when a key changes another button than the one that you are on, such as the filter of an empty message log; it said "Nothing changes here."
- **mod**: A class of the layer had the same name as one of the game, so the game could use the code of the wrong one and crash, with the preferences, the shops and seven other screens. It did so only in the build that looks for faults with memory.
- **mod**: Control+E is gone. The left bracket repeats what was said, and the message log, on the slash, has every message.
- **mod**: The one reader reads boarding. Of each thing its value, its size, whether it is installed, and whether there is no room for it. The odds of a capture are behind the period before you begin one. In the fight it is
  said what happened, and of the numbers only the one that you asked for last.
- **game**: At boarding a line stands under the names of the columns, and the list follows the arrows at once. What explains the last thing in the list no longer shows on the free cargo space under it.

## 24 December 2026

- **mod**: The one reader reads the logbook. An arrow says the month or the subject, and the year when that changes; the period goes through the entries a paragraph at a time, each with its date or its name.
- **mod**: When you choose another row the period begins with what is about that row, also if you had gone on to the rest of the screen before. The buttons + and - of the map say what they do.
- **game**: An entry in the logbook says in which system it was written; only a click showed that, on the map. The list of pages scrolls to the selected one, also as it opens, and no further than its end.
- **mod**: The one reader reads the message log. The arrows go from message to message, Page Up and Page Down from day to day, Home and End to the oldest and the newest. The filter on I is a checkbox that says
  whether it is on, and the arrows go by it; both went unnoticed.
- **mod**: A row with the same text as the one before it is said with its number, "32 of 33", also where the list scrolls; the arrow was silent there. What a key changes beside the list is said once, also if you
  had asked for that last.
- **mod**: The one reader reads the ship information. Left and Right go from ship to ship, with the value that was said last, and Up and Down go through what is aboard: outfits, weapons with their place on the ship, also the
  empty ones, and cargo. An outfit or cargo that is chosen there C jettisons, and W moves a weapon, with a button that says so; Tab and Space no longer do. Mission cargo is said by its name.
- **game**: When several of an installed outfit are jettisoned the game proposes all of them; it proposed none.
- **game**: When you make the chosen ships a group, with Control and a digit, a message says how many it has; nothing told that it was done.
- **game**: In the player information Page Up, Page Down, Home and End choose a ship; they only moved the list, so that the chosen one could be out of sight.
- **mod**: What a key brings is told from what changes by itself, such as the time that you have played. Where the game tells it, the semicolon says which row it is, "2 of 4".
- **mod**: The one reader reads the player information. Of each ship its fuel is said too, and what only its colour told: your flagship, a disabled or destroyed one, a fighter, and one that is not where you are; and when
  more are chosen, how many. What stands of the pilot is behind the period, with its explanation on the apostrophe, and the two tabs are buttons.
- **mod**: A heading that has a value of its own, such as "piracy threat: 0%", is said by itself, and the button of the page that is open is no longer among what you can do there. If a key only changes a button, such as "Park All", that is said
  in place of "Nothing changes here."
- **mod**: In the shops V opens a list of checkboxes for what they show: for sale, installed, in cargo, in storage, and too expensive. Enter or Space switches one, Escape closes, and the semicolon says which
  are off. The first four could only be switched with the mouse, and whether they were on was not said; the last is new, and the only one in the shipyard.
- **mod**: In the shops it is said when an arrow among your own ships chooses another article, because the next ship has not got the one that was chosen; the next key worked on it unheard. Space works once, however
  long it is held, as Enter does.
- **mod**: In the shops Page Down and Page Up go to the first article of the next kind and of the one before, in place of only scrolling, and beside each kind stands how many articles it has: "Guns, 12".
- **mod**: The shops crashed with a ship whose name stands between square brackets, such as "[Calico]", or is nothing but an underscore. The main menu took the first for a button,
  and now says it as a name.
- **mod**: The one reader is divided by subject, so that each part can be found and changed by itself; nothing changes for a player.
- **mod**: In the shops long names and numbers no longer make the reader say "nothing chosen". What changes at the chosen one of the other list is said, of several chosen ships how many are parked or cannot fly, and "Find" is
  among the buttons. After finding an article only that is said, and not all of its values.
- **game**: In the shops the price of a licence stands behind its name; it is taken with the first outfit that needs it, without a word.
- **mod**: In the main menu and at a saved game the model of the ship is said, which was only drawn there.
- **mod**: In the shops your own ship says that it is parked, or cannot fly, and how many are chosen; the apostrophe says why it cannot. When you take out its engine you hear that at once.
- **game**: After finding an article in a shop the arrows go on from it, also when they went through your own ships before.
- **mod**: The one reader reads the shipyard and the outfitter. An arrow says the kind when it changes, the name and how many you have, in at most 8 words in place of 20. Every value of
  the article is behind the period, with the price that is really asked, and Tab says the same value of your own ship, of which the outfitter said nothing.
- **mod**: Where the arrows go through a list, the period goes on to the buttons, so that the apostrophe explains those too.
- **mod**: In the shops it is caught which list a text belongs to, the articles or the own ships, for the one reader; nothing changes for a player yet.
- **mod**: After a sentence that ends with a quote or a bracket no second full stop follows any more, which was to be seen on the braille display.
- **mod**: In the controls a command always says that it waits for its new key; it left that out where the old one was used more than once.
- **game**: The third button of a dialog, "Unset" at a game rule without a value and "Random" at the name of a ship, could be switched off by chance until something was typed.

## 23 December 2026

- **mod** 28b79ec2: The one reader reads conversations, dialogs and hails too. What is new in a story is read as before, but the period and the comma go through it one
  paragraph at a time, the answer you chose is not repeated, and the semicolon names every answer. In a dialog the arrows up and down go through the text.
- **mod**: While you type, a button that becomes available says so, and the arrow up says what is typed so far. Moving a cursor through the
  field with the arrows is gone; the game itself only types at the end.
- **mod**: Enter works once, however long it is held; it cut off the story of a conversation, and could go on to a button that was not read yet.
- **mod**: To delete a pilot no name is typed any more: the question starts on "Cancel", and the arrow to the right goes to "OK".
- **mod**: The support for the pages of the plugin mission.helper is gone.
- **game** f3ebc684: To demand tribute, to leave game rules that will be locked and to clear the message log the game asks first, and now "Cancel" is chosen there as it
  opens. No button was, though it was said that "OK" was, and Enter did nothing.
- **game**: Enter loads the chosen saved game. The letter does nothing any more where the button is unavailable, for a pilot without a saved game.
- **game**: The list of pilots opens where the chosen pilot is, and after deleting a saved game the chosen one is in view; with more than 14 it could be out of sight.
- **mod** 6bd676e8: The one reader reads the main menu, the pilots with their saved games, and the choice of a new pilot too. An arrow says one name in place of up to 105
  words, and the rest waits behind the period, the credits of the game among them. What the player does not know yet, "???" on the screen, is said as "unknown".
- **mod**: On the screens that the one reader reads, Alt+Enter switches the full screen again; it pressed the button that was read last, and on "Quit" that closed the game.
- **mod**: That a key is used more than once is said also while only the keys are gone through, and a button that does nothing says so with Shift as well.
- **mod** 18dd9f9b: When you land, the description of the planet is read after its name, and not again when you come back from trading or the bank.
- **mod** 85aa3121: The one reader reads the planet, trading, the bank, hiring and the spaceport too. The planet is called by its name, and behind the
  period the crew salaries, the own income, the total per day, the numbers of the whole fleet, the credits and the date are said as well.
- **mod**: On the screens that the one reader reads, only what a key changed is said, such as the amount held, the free space and the credits, and a key that
  does nothing says so. What several goods bring no longer goes to the chosen one, and storing outfits is no longer "Sold for 0 credits".
- **mod**: A key that opened a screen does nothing there as long as it is held; Enter held a little too long on "Trading" went on to buy.
- **mod**: On the screens that the one reader reads, the apostrophe says what the game explains of the thing or the value that was said last; only the mouse could
  call that up. The real mouse no longer lights up a row there, nor does X work on what lies under it; it still clicks and drags, but calls
  up no explanation and its wheel does nothing there.
- **game**: The game rules show which of their two pages is open, as the preferences do.
- **mod**: On the screens that the one reader reads, the period and the comma go through the values one at a time: first those of what is chosen, then what else
  stands there, such as the description of a plugin. The value stays while you go on through the list; the semicolon leaves these texts out now.
- **game**: In the preferences and the game rules X works on the chosen row also before an arrow was pressed; it took the key of another command, or did
  nothing. After coming back to a page the arrows go on from the chosen row, and Enter warns, as a click does, before the key of the menu is changed.
- **mod** 220fe35d: The one reader for all screens begins, on the preferences, the game rules and the list of controls profiles. There titles and descriptions are said now,
  and the semicolon says where you are and what you can do, in place of F2. Control+F2 is gone, for the screen of the controls lists the keys.
- **mod** 220fe35d: On the planet and in the main menu Enter presses the button that was read; when the buttons had changed it could press another. Home and End
  are gone there.
- **game**: Shift+R removes a saved game and Shift+D disowns a ship, as their buttons do; only the mouse could.
- **mod**: The help of each screen (F2) is laid beside what the game does. It names the brackets, says that C on the map calls off where the escorts
  were sent, that R in the shipyard rewires a locked ship, and names some keys it left out.
- **mod**: How to stop the ship, and how to call off a jump without a route, is said with the keys that are set. It still named the arrows, which
  steer no more since WASD is the default.
- **mod** d4081654: The brackets repeat what was said and go forward again, in place of Control+Page Up and Control+Page Down. They are commands of the game,
  in a controls profile of our own, "Screen reader (WASD)"; in it F12 is fast forward and Caps Lock is left to NVDA. Who never saved or chose a
  profile gets it, and who did hears that his lacks them.
- **game** 654ee752: Once installed, the game had no key for anything and stopped when a set of keys was chosen, for the sets lay outside their folder. Now they are in it.
- **mod**: The sentences of the new layer stand in `data/_ui/layer.txt`, where a plugin can translate them. The first are those for a
  pause and for fast forward, in the same words as before.
- **game** 6dfdb110: A message from the engine and one from a key at the same moment could crash the game, for both wrote the message log. Now they wait for each other.
- **mod** 6f480879: Speech and braille go through NVDA's own client, which comes with the game; other screen readers and SAPI are no longer supported. A key
  stops what is being said and nothing else does, so the salary at take-off and the description of a spaceport are no longer cut off, and warnings
  reach the braille display. Control+Page Up repeats the last text, then those before it; Control+R and Control+F12 are gone, and do what R and F12 do.

## 22 December 2026

- **mod** b281a524: What the game draws is caught by a part of our own, with filled areas and pictures, for the one reader that is to come. In the
  review list two lists that stand beside each other no longer run into one item, and a text with a shadow is there once.
- **game** 4fafb514: A name that begins with #, such as a ship called "#1", was gone after saving and loading. It stays now.
- **tool** 4c424243: The bridge is one object now, with nothing loose around it, and answers as before. Four calls that the compiler warns about are
  replaced, so that every warning can be an error.
- **mod** f47a3ccf: Deadlines were a day too kind, failed missions still counted as destinations, a job was accepted without its name, and
  cargo in flight was always 0. All four are right now.
- **game** bf850462: The player's own ship fires at the asteroid it is ordered to mine; only escorts did.
- **mod** 263202f0: In shops, trading and hiring Control with a key of the mod also bought or sold. Now it means the same on every screen,
  and Control+Enter acts only on the item just read. No more twenty at once with Control and B, S or R in the shops.
- **mod** 6036afaf: Deleting a pilot starts on Cancel; one Enter deleted it with all saves.
- **mod** 3dc7d386: Two compiler warnings.
- **mod** 1e45d20a: The dialog that chooses a set of keys is read; it was silent.
- **game** 6adb8668: X resets the setting chosen with the arrows, not only the one under the mouse.
- **mod** ac30a0ec: Text in scroll areas (dialogs, salaries, tribute, licences) is caught as long as it is on the screen, not for one frame.
- **game** be0c661a: The default number of escorts, pasting a pilot's name, and clicking a row in a list dialog work as meant.
- **tool** bde1f242, ef6eeba8, e88d8f11: A program on the same machine can question and operate the running game, to test the mod.
  Shut unless `ES_BRIDGE` names a port.
- 7f04dfa1: The game's master of 22 December 2026 (a7adf423) merged in, 120 commits after v0.11.4. All tests pass.
