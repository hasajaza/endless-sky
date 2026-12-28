# Playing with a screen reader

Everything in the game is said and shown in braille by NVDA, and everything can be done with the keyboard. NVDA has to
run; other screen readers get nothing. There are no sounds to steer by: your ship flies, lands, fights and mines on
your orders. Nothing is told that a sighted player could not know.

This is about the version that it comes with. The older one by hasajaza has other keys, and documents of its own.

## How to listen

- **Up and Down** go through what there is: the buttons of a screen, the rows of a list, the things around your ship.
  **Enter** uses the one that they said last.
- **Period and comma** go through the values of what is chosen, one at a time, and then through what else stands on the
  screen. The value stays while you go on through a list: so after the price of one good you hear that of the next. A
  button that you come to in this way has a letter of its own, that is said with it.
- In flight the period goes through the state of your target and of your own ship: shields, hull, fuel, speed. There it
  begins with the first again after any other key.
- **Apostrophe** explains the value, the button or the setting that was said last.
- **Semicolon** says where you are and what is chosen, and in flight also your route and what asks for you there.
- **The brackets**: left repeats what was said, and then what came before it; right goes forward again.
- **Control with F1** opens a window with every key that does something at that moment. Down and Up go through them,
  Escape closes it. F1 gives the help of the game itself.

A key stops what is being said. Where you type something all signs belong to the text; there Up says what is typed so
far. All keys stand in [the keys of every screen](keys.md), and you can give a command another one in the preferences,
under Controls.

**If you played the game before** it keeps the keys that you had, and then other keys go through what is around your ship
than it says here: End and Home, Page Down and Page Up where the arrows steer. For the keys of this document go to the
preferences, press E, and choose "Default: Screen reader (WASD)".

## Beginning

1. In the main menu N makes a new pilot. Choose how you begin, press S, and type a first and a last name.
2. A story follows. Up and Down go through your answers, Enter gives one.
3. You come to a shipyard with borrowed money. Down goes through the ships, the period through what each can do. B buys
   one, and asks for its name; L leaves.

The game saves by itself each time that you leave a planet, and when you quit on one. If you quit in space, you begin
again from the last planet. Escape leads to the main menu, and back again.

## How a trip goes

You earn by taking jobs, by trade, and later by fighting or mining. A trip is always the same:

1. On a planet, press J for the job board, and A to take a job; or T, to buy goods that are cheap here. D departs.
2. In space, M opens the map. It begins with where your missions lead. Enter plans the route, and M closes the map.
3. J jumps, and goes on along the whole route.
4. Where something asks for you, such as a mission or an enemy, or where your fuel is not enough to go on, the game
   pauses and says so. Give your ship its order, and press P to let time go on.
5. L lands. If your job ends there you are paid.

Without a map you get about as well. In flight Right goes to another kind of things, such as planets, exits or enemies,
Down to the next of these, and Enter sends your ship there: to land, jump, attack, board, mine or pick up.

## What the game does in its own way

- Landing on a planet with a port fills your tank and repairs your ship. A jump mostly takes 100 fuel. If you have none
  left where there is no port, go to a friendly ship, press Enter to hail it, and ask for help.
- The key for "Reverse" is no brake: most ships only turn around. With Shift it stops your ship.
- J without a route jumps to whatever lies ahead of your ship. You hear so, with the key that stops it.
- On a planet the cargo of all your ships lies in one hold.
- The first ship in the player information is the one that you fly. On a planet, Control and Shift with Up moves the
  chosen ship to the top.
- Your other ships need crew and fuel of their own. They follow you, and get your orders all together. Enter on one of
  them gives them to that ship alone, and once more to all again. Control with a digit makes a group of those that get
  your orders, and that digit chooses them. If all of them do, Control with a digit empties that group.
- A system that you have never been in is "unexplored", and often has no name yet. Going there tells it, and so does a
  map from an outfitter.
- To mine, one of your ships needs an asteroid scanner, and yours a weapon that takes no ammunition.
- A story can wait until something else has happened, and nothing tells you so. In the logbook F shows only the entries
  with a certain word in them, so that you can read what went before.

## When something goes wrong

- **Nothing is said.** NVDA has to run, and the folder "nvda" has to stand beside the folder "data".
- **The game hangs while it loads, or stops after some minutes.** That happens with some graphics that are built into the
  processor. In the preferences, under Settings, set "Reduce large graphics" to "all", and start the game again. If you do
  not get that far, close the game, and see to it that the file "preferences.txt" has the line
  `"Reduce large graphics" 2`. A new driver for your graphics can help as well.
- **Enter in flight says that a setting is off.** Your ship needs "Control ship with orders" and "Automatic firing". They
  stand in the preferences, under Settings, and who played the game before can have them off.
- **A key does something else than it says here.** The game knows a key by its place, that of an American keyboard. On
  another one letters and signs can stand elsewhere. The preferences tell which keys you have, under Controls.
- **You want to hear what other ships say to each other.** Switch on "Chatter of other ships" in the preferences. While it
  is off the message log has it, on the slash.

Your pilots, your settings and the files below stand in `%APPDATA%\endless-sky`, the same folder as that of the ordinary
game. "accessibility log.txt" has every key and everything that was said since the last start, and "errors.txt" what the
game found wrong. They tell what happened to whoever looks for a fault. Please do not report one in this version to the
makers of the game.
