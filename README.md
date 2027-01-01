# SEED

Called EDM Machine up to v0.07; the files of the build, the .rfm1's id and the browser's store keep that name, so favorites stay.

A firmware for the M-VAVE FM-1 synthesizer by Owi Mahn. Dial a number from 0 to 999 999 999, press REC, and a whole dance track of four to seven minutes is composed. The same number is always the same song.

**Over 10,000 years of music:** there are a billion numbers, and a song lasts 5 minutes and 27 seconds on average. Playing them all, day and night, would take about 10,350 years.

![The screens](docs/screens.png)

**Play it, or install it from the browser, with a manual:** [owimahn.de/seed](https://owimahn.de/seed/)

## New in v0.09

**More UI consistency:** the numbers give the same songs as before, only the way through them is clearer.

- **Nothing gets lost by a tap:** if you changed tempo, sounds or effects, REC on the same number has to be held before it puts them back. What you changed is kept in a free slot when the next song comes, not only loops. ERASE works once, then the keys load again, and SAVE closes the slots instead of writing over one
- **The same button does the same thing:** on both screens of SEQ, REC writes and SAVE stores. LFO goes favorites, history, HOME, like all the others
- **Sounds inside the piano roll:** PRESETS chooses the track, ALGORITHM its sound
- **Track levels on the FX page:** KNOB 1 chooses a track, KNOB 2 switches it, KNOB 3 sets its level
- **Hold EDIT or ENV** while its page is open and only that page is as composed again
- **One word for one thing** on all screens: track, favorite, slot

## Since v0.085

- **The arpeggio goes into the piano roll:** with ARP on and REC lit, the roll writes the notes the arpeggio plays, not the keys you hold. While the song plays, hold a chord; while it stands still, tap one chord after the other and each fills the loop from its bar on. Quarters, eighths and sixteenths fit; what you wrote by hand stays
- **Echo and hall differ from song to song,** from almost dry to wide, and most songs are clearly drier than before. FX twice shows how much a song has, and KNOB 1 and 2 go from nothing to twice the full amount. Repeats and pump show their real values too
- **SEQ opens the piano roll at once,** the parts and their loops are its second screen. LFO shows the favorites first, then the history

## Since v0.084

- **Nine tracks on the white keys** (FX): switch kick, snare, tops, bass, chord, lead, pluck, FX and your own playing off and on. What is off is silent in the mix and over MIDI, the stems stay complete. It stays that way from song to song, so a number can be drums only; YOU comes back as soon as you play
- **Seven punch-ins next to them,** as long as you hold them: low pass, high pass, reverse, gate, 1/8, 1/16 and STOP, which slows the song down like a record and brings it back in time when you let go

## Since v0.083

- **Piano roll:** your own loop of 16 to 64 steps over the song, written step by step or live
- **A QR code on the screen** takes the song, its effects, tempo, key, swing and your loop to the web page
- **16 slots** for songs with everything you changed; every new song starts on a free one, and a loop is kept there by itself
- **MIDI:** clock, start and stop in over USB and the TRS jack, out over USB; the eight tracks and what you play go out over USB, each on a channel of its own
- **Effects to set:** echo (amount, time, repeats), hall (amount, size) and pump
- **A ninth stem:** your loop, as WAV and in the MIDI file

## Take the song into your DAW

On [owimahn.de/seed](https://owimahn.de/seed/#sd-play) the browser renders any number as **up to 9 stereo stems**: kick, snare, tops, bass, chord, lead, pluck, FX and your own loop, each a WAV file (44.1 kHz, 16 bit). It also saves the song as a MIDI file with notes, tempo, parts and filter moves. Press GLOBAL four times on the FM-1 and scan the square: the page opens with that song, its effects and your loop. Tracks that are off are in the stems all the same. Instruments swapped with ENV and the levels of the tracks stay on the FM-1. The files are made on the web page, not on the FM-1 itself.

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
- The keys play on top: KNOB 1 track, KNOB 2 sound, KNOB 3 level; the white keys are the song's own scale
- SEL chooses the kind of song: KNOB 1 one of 8 genres, KNOB 2 one of 8 kinds, KNOB 3 rolls a random number of that kind. ENV swaps the instruments of the song that plays; held while its page is open, it puts them back
- GLOBAL says what comes after the song: KNOB 1 repeats it, KNOB 2 composes the next by itself, KNOB 3 stays in the genre or kind. Pressed again: MIDI (clock off, follow or send; notes out; own sound), the channels of the nine tracks, and the square to scan
- LFO: the favorites, up to 100; once more: the last 50 songs; once more: HOME. KNOB 1 scrolls, REC composes. SAVE makes the number a favorite, or no longer. Held, it opens the 16 slots: hold it and press a white key to store; let go, and the white keys load, or store or erase once (KNOB 1). SAVE closes them. When another song comes, what you changed goes into a free slot by itself
- SEQ: the piano roll. SELECT its length, REC lets the keys write, or the arpeggio if ARP is on; KNOB 1 step, KNOB 2 note, KNOB 3 length (0 erases it), PRESETS the track, ALGORITHM its sound, REC held clears all, SAVE stores. SEQ once more, where REC writes as well: KNOB 1 goes from part to part, KNOB 2 loops 1, 2, 4, 8 bars or the part. ARP plays held keys one after the other in time (KNOB 1 direction, KNOB 2 rate, KNOB 3 octaves). EDIT: KNOB 1 tempo, KNOB 2 key, KNOB 3 swing of the song that plays; EDIT held puts them back. REC on the number that plays has to be held once something was changed: then the whole song is as composed
- FX: the white keys 1 to 9 switch the eight tracks and YOU off and on, for the ear and for the notes that go out; the lights show what is on, HOME says how many are off. KNOB 1 chooses a track, KNOB 2 switches it, KNOB 3 sets its level. Hold 10 to 16: LPF, HPF, REV, GATE, 1/8, 1/16, STOP. FX again: echo and hall, then echo and pump, on KNOB 1 to 3
- Thin lines at the top left show how many screens a button has
- 64 kinds of song in 8 genres, 128 instruments in 8 groups, 8 channels that all play at once, on both cores
- `tools/forge.c` makes the library the composer works with (tunes, basses, arpeggios, chords, drums, fills, forms): it invents millions, judges them and keeps the best of every kind. `core/compose.c` lets 60 bands audition from it for each number, works the winner out and writes the song down

Status: v0.09, an early test version. Use it at your own risk.

SEED doesn't read the projects of other firmwares, and installing it can delete them, so back up first. Its history and favorites lie in corners that Ghost Beat leaves free: saving in Ghost Beat can delete them. The 16 slots have a flash sector of their own (0xFE000); if another firmware keeps something there, SEED asks before it writes.

## Build

`base/` is [fm1-base](https://github.com/charlesvestal/fm1-base) (commit 548a2b0), so clone with `--recursive`.

- `./build.sh` makes the firmware (needs `JIELI_TOOLCHAIN` and `AC79_SDK`), `tools/budget.py` says who takes how much of the flash
- `sh port/web/build.sh` makes a version that plays in a browser, `web/site/build.py` the page on owimahn.de, `web/build.py` a German installer in one file
- `sh tools/build_rfm1.sh` makes the `.rfm1` for RemoteFM1 on iPhone and iPad (test: `node tests/rfm1.mjs FILE`)
- `cc -O2 tools/forge.c -lm -o forge && ./forge core/lib.h`, `tools/pcm.py core/pcm.h`, `tools/type.py`, `tests/calibrate.py` make the tables (another library makes other songs of the same numbers)

Tests: `tests/songs.c` (thousands of numbers), `tests/cores.c`, `tests/ui.c`, `tests/midi.c` (clock, notes, roll, slots), `tests/nav.c` (the way through the pages), `tests/arp.c` (the arpeggio into the roll), `tests/link.c` (the square on the screen; `tools/qr.py` reads it back), `tests/basic.txt` (fm1-base's simulator).

## Thanks

MIT licence, the installer MPL-2.0. Underneath work fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita, Hügelton Instruments (both MPL-2.0). Saws, filter, echo, space and limiter grew out of OM-2 and Ghost Beat. The screen's start-up values are from h1 by Jake Handy (MIT). Small letters: Barlow by Jeremy Tribby (OFL). M-VAVE and FM-1 are trademarks of their owners.
