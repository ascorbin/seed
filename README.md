# SEED

Called EDM Machine up to v0.07; the files of the build, the .rfm1's id and the browser's store keep that name, so favorites stay.

A firmware for the M-VAVE FM-1 synthesizer by Owi Mahn. Dial a number from 0 to 999 999 999, press REC, and a whole dance track of four to seven minutes is composed. The same number is always the same song.

**Over 10,000 years of music:** there are a billion numbers, and a song lasts 5 minutes and 27 seconds on average (measured over 60,000 random numbers). Playing them all, day and night, would take about 10,350 years.

![The screens](docs/screens.png)

**Play it, or install it from the browser, with a manual:** [owimahn.de/seed](https://owimahn.de/seed/)

## Take the song into your DAW

On [owimahn.de/seed](https://owimahn.de/seed/#sd-play) the browser renders any number as **up to 8 stereo stems**: kick, snare, tops, bass, chord, lead, pluck and FX, each a WAV file (44.1 kHz, 16 bit). The number from your FM-1 gives the same song there. It also saves the song as a MIDI file with notes, tempo, parts and filter moves. This works on the web page, not on the FM-1 itself.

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
- GLOBAL says what comes after the song: KNOB 1 repeats it, KNOB 2 composes the next by itself, KNOB 3 stays in the genre or kind
- LFO: the last 50 songs; once more: the favorites, up to 100. KNOB 1 scrolls, REC composes. SAVE makes the number a favorite, or no longer
- SEQ: KNOB 1 goes from part to part, KNOB 2 loops 1, 2, 4, 8 bars or the part. ARP plays held keys one after the other in time (KNOB 1 direction, KNOB 2 rate, KNOB 3 octaves). EDIT: KNOB 1 tempo, KNOB 2 key, KNOB 3 swing of the song that plays, until the next REC
- FX, then hold white keys: 16 punch-in effects on the whole mix
- 64 kinds of song in 8 genres, 128 instruments in 8 groups, 8 channels that all play at once, on both cores
- `tools/forge.c` makes the library the composer works with (tunes, basses, arpeggios, chords, drums, fills, forms): it invents millions, judges them and keeps the best of every kind. `core/compose.c` lets 60 bands audition from it for each number, works the winner out and writes the song down

Status: v0.071, an early test version. Use it at your own risk.

SEED doesn't read the projects of other firmwares, and installing it can delete them, so back up first. Its history and favorites lie in corners that Ghost Beat leaves free: saving in Ghost Beat can delete them.

## Build

`base/` is [fm1-base](https://github.com/charlesvestal/fm1-base) (commit 548a2b0), so clone with `--recursive`.

- `./build.sh` makes the firmware (needs `JIELI_TOOLCHAIN` and `AC79_SDK`), `tools/budget.py` says who takes how much of the flash
- `sh port/web/build.sh` makes a version that plays in a browser, `web/site/build.py` the page on owimahn.de, `web/build.py` a German installer in one file
- `sh tools/build_rfm1.sh` makes the `.rfm1` for RemoteFM1 on iPhone and iPad (test: `node tests/rfm1.mjs FILE`)
- `cc -O2 tools/forge.c -lm -o forge && ./forge core/lib.h`, `tools/pcm.py core/pcm.h`, `tools/type.py`, `tests/calibrate.py` make the tables (another library makes other songs of the same numbers)

Tests: `tests/songs.c` (thousands of numbers), `tests/cores.c`, `tests/ui.c`, `tests/basic.txt` (fm1-base's simulator).

## Thanks

MIT licence, the installer MPL-2.0. Underneath work fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita, Hügelton Instruments (both MPL-2.0). Saws, filter, echo, space and limiter grew out of OM-2 and Ghost Beat. The screen's start-up values are from h1 by Jake Handy (MIT). Small letters: Barlow by Jeremy Tribby (OFL). M-VAVE and FM-1 are trademarks of their owners.
