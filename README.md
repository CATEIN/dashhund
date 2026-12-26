# Dashhund

![Dashhund: learn Morse code](store/banner.png)

Learn Morse code on your Pebble. Each letter is a picture with its dots and dashes hidden
inside, and you spell real words from the first lesson.

| Picture hints | From memory | Numbers | Finale |
| --- | --- | --- | --- |
| ![Dog, with a dash for a body and dots for eyes](store/screenshots/emery_1_picture.png) | ![The letter O](store/screenshots/emery_2_letter.png) | ![The number one above its marks](store/screenshots/emery_4_numbers.png) | ![All 26 pictures going past](store/screenshots/emery_3_finale.gif) |

For Pebble 2 Duo, Pebble Time 2 and Pebble Round 2. It runs entirely on the watch.

**[Get it on the Pebble appstore](https://apps.repebble.com/592e2250dc6f4899a4b7ede5)**

## Controls

| Button | Action |
| --- | --- |
| Up | dot |
| Down | dash |
| Select | send the letter now, or show the hint if nothing is typed |
| Hold Select | menu: letters, practice letters, numbers, challenge, settings |

A letter is judged after a pause, as with Gboard's morse keyboard. The hint's name returns
after three mistakes and its picture after four.

**Practice letters:** Up and Down move, Select picks, Back starts. The bar under a letter
shows how well you know it. Unpick everything to return to the lesson.

**Milestones:** a message at a quarter, half and three quarters of the letters, and a
finale at all 26, which unlocks:

- **Numbers:** taught like the letters. Google's trainer has none, so the hints are our own.
- **Challenge:** as many letters as you can in 60 seconds, with no hints. Each is judged at
  once, without the pause, and it does not affect what you have learned.

**Settings:** vibration strength, beeps (not on Round 2, which has no speaker), letter timeout, Down only (tap for dot, hold for dash),
vibe new letters once, reset progress.

## Develop

- `bash build.sh` (in WSL) tests the lesson logic and writes `dashhund.pbw`. It needs the Pebble
  SDK (pebble-tool 5.x, SDK 4.44) and gcc.
- `pebble install --phone <phone IP> dashhund.pbw` installs it.
- `python art/build_icons.py` regenerates every icon from its source shapes.
- `store/` has the appstore listing and its art.
- `src/c/game.c` is the lesson logic; `main.c` is the game screen, `picture.c` the pictures
  and their stretch, `cards.c` the messages and finale, `letters.c` the practice grid, `settings.c` the menus and `vibe.c` the vibrations.

## Credits and licence

Based on [Morse Learn](https://github.com/googlecreativelab/morse-learn) by Google Creative Lab,
which supplied the lesson design, the object for each letter and the word list. The icons are
redrawn to the [Pebble iconography style guide](https://github.com/pebble-dev/iconography/blob/master/STYLE-GUIDE.md).
Dashhund is not a Google product.

Licensed under the [Apache License 2.0](LICENSE), like the original; see [NOTICE](NOTICE).
