# SEED

Called EDM Machine up to v0.07; the files of the build, the .rfm1's id and the browser's store keep that name, so favorites stay.

A firmware for the M-VAVE FM-1 synthesizer by Owi Mahn. Dial a number from 0 to 999 999 999, press REC, and a whole dance track of four to seven minutes is composed. The same number is always the same song.

**Over 10,000 years of music:** there are a billion numbers, and a song lasts 5 minutes and 27 seconds on average. Playing them all, day and night, would take about 10,350 years.

![The screens](docs/screens.png)

**Play it, or install it from the browser, with a manual:** [owimahn.de/seed](https://owimahn.de/seed/)

## New in v0.084

- **Nine tracks on the white keys** (FX): switch kick, snare, tops, bass, chord, lead, pluck, FX and your own playing off and on. What is off is silent in the mix and over MIDI, the stems stay complete. It stays that way from song to song, so a number can be drums only; YOU comes back as soon as you play
- **Seven punch-ins next to them,** as long as you hold them: low pass, high pass, reverse, gate, 1/8, 1/16 and STOP, which slows the song down like a record and brings it back in time when you let go

They take the place of solo, mute and the 16 effects of v0.083. The numbers give the same songs as before.

## Since v0.083

- **Piano roll:** your own loop of 16 to 64 steps over the song, written step by step or live
- **A QR code on the screen** takes the song, its effects, tempo, key, swing and your loop to the web page
- **16 places** for songs with everything you changed; every new song starts on a free one, and a loop is kept there by itself
- **MIDI:** clock, start and stop in over USB and the TRS jack, out over USB; the eight layers and what you play go out over USB, each on a channel of its own
- **Effects to set:** echo (amount, time, repeats), hall (amount, size) and pump
- **A ninth stem:** your loop, as WAV and in the MIDI file

## Take the song into your DAW

On [owimahn.de/seed](https://owimahn.de/seed/#sd-play) the browser renders any number as **up to 9 stereo stems**: kick, snare, tops, bass, chord, lead, pluck, FX and your own loop, each a WAV file (44.1 kHz, 16 bit). It also saves the song as a MIDI file with notes, tempo, parts and filter moves. Press GLOBAL four times on the FM-1 and scan the square: the page opens with that song, its effects and your loop. Tracks that are off are in the stems all the same. Instruments swapped with ENV and the levels of the layers stay on the FM-1. The files are made on the web page, not on the FM-1 itself.

## The 64 kinds

| Genre | Kinds |
| --- | --- |
| **House** | deep house, tech house, progressive house, french house, tropical house, acid house, Chicago house, afro house |
| **Techno** | club techno, peak time, melodic techno, Detroit, acid techno, dub techno, hypnotic, raw techno |
| **Hard** | hard techno, hardstyle, industrial, gabber, schranz, hard trance, rawstyle, hardgroove |
| **Minimal** | minimal techno, microhouse, clicks, deep minimal, rominimal, dub minimal, minimal tech, loops |
| **Trance** | uplifting, psytrance, progressive trance, Goa, tech trance, eurotrance, darkpsy, balearic |
| **Bass** | dubstep, trap, future bass, drum and bass, UK garage, breakbeat, jungle, liquid |
| **Mainstage** | big room, electro house, synthwave, future house, slap house, eurodance, italo disco, complextro |
| **Experiment** | free form, glitch, IDM, broken techno, drone, noise, polyrhythm, ambient techno |

## How it plays

- SELECT, ALGORITHM, PRESETS turn the three groups of digits (hundreds, thousands, millions), REC composes, PLAY plays and stops, KNOB 4 scrolls through the song
- The keys play on top: KNOB 1 group, KNOB 2 sound, KNOB 3 level; the white keys are the song's own scale
- SEL chooses the kind of song: KNOB 1 one of 8 genres, KNOB 2 one of 8 kinds, KNOB 3 rolls a random number of that kind. ENV swaps the instruments of the song that plays
- GLOBAL says what comes after the song: KNOB 1 repeats it, KNOB 2 composes the next by itself, KNOB 3 stays in the genre or kind. Pressed again: MIDI (clock off, follow or send; notes out; own sound), the channels of the nine parts, and the square to scan
- LFO: the last 50 songs; once more: the favorites, up to 100. KNOB 1 scrolls, REC composes. SAVE makes the number a favorite, or no longer. Held, it opens the 16 places: hold it and press a white key to store; let go, and the white keys load, or erase (KNOB 1)
- SEQ: KNOB 1 goes from part to part, KNOB 2 loops 1, 2, 4, 8 bars or the part. SEQ once more: the piano roll. SELECT its length, REC lets the keys write, KNOB 1 step, KNOB 2 note, KNOB 3 length (0 erases it), REC held clears all, SAVE stores. ARP plays held keys one after the other in time (KNOB 1 direction, KNOB 2 rate, KNOB 3 octaves). EDIT: KNOB 1 tempo, KNOB 2 key, KNOB 3 swing of the song that plays, until the next REC
- FX: the white keys 1 to 9 switch the eight layers and YOU off and on, for the ear and for the notes that go out; the lights show what is on, HOME says how many are off. Hold 10 to 16: LPF, HPF, REV, GATE, 1/8, 1/16, STOP. FX again: echo and hall, then echo and pump, on KNOB 1 to 3
- Thin lines at the top left show how many screens a button has
- 64 kinds of song in 8 genres, 128 instruments in 8 groups, 8 channels that all play at once, on both cores
- `tools/forge.c` makes the library the composer works with (tunes, basses, arpeggios, chords, drums, fills, forms): it invents millions, judges them and keeps the best of every kind. `core/compose.c` lets 60 bands audition from it for each number, works the winner out and writes the song down

Status: v0.084, an early test version. Use it at your own risk.

SEED doesn't read the projects of other firmwares, and installing it can delete them, so back up first. Its history and favorites lie in corners that Ghost Beat leaves free: saving in Ghost Beat can delete them. The 16 places have a flash sector of their own (0xFE000); if another firmware keeps something there, SEED asks before it writes.

## Build

`base/` is [fm1-base](https://github.com/charlesvestal/fm1-base) (commit 548a2b0), so clone with `--recursive`.

- `./build.sh` makes the firmware (needs `JIELI_TOOLCHAIN` and `AC79_SDK`), `tools/budget.py` says who takes how much of the flash
- `sh port/web/build.sh` makes a version that plays in a browser, `web/site/build.py` the page on owimahn.de, `web/build.py` a German installer in one file
- `sh tools/build_rfm1.sh` makes the `.rfm1` for RemoteFM1 on iPhone and iPad (test: `node tests/rfm1.mjs FILE`)
- `cc -O2 tools/forge.c -lm -o forge && ./forge core/lib.h`, `tools/pcm.py core/pcm.h`, `tools/type.py`, `tests/calibrate.py` make the tables (another library makes other songs of the same numbers)

Tests: `tests/songs.c` (thousands of numbers), `tests/cores.c`, `tests/ui.c`, `tests/midi.c` (clock, notes, roll, places), `tests/link.c` (the square on the screen; `tools/qr.py` reads it back), `tests/basic.txt` (fm1-base's simulator).

## Thanks

MIT licence, the installer MPL-2.0. Underneath work fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita, Hügelton Instruments (both MPL-2.0). Saws, filter, echo, space and limiter grew out of OM-2 and Ghost Beat. The screen's start-up values are from h1 by Jake Handy (MIT). Small letters: Barlow by Jeremy Tribby (OFL). M-VAVE and FM-1 are trademarks of their owners.
