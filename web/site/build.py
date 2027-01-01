#!/usr/bin/env python3
"""SEED's page on owimahn.de, one WordPress Custom HTML block: web/site/build.py FWSC UPLOADS_URL/ OUT [GITHUB_URL]"""
import sys, re, base64, hashlib, html, pathlib
fw, url, out = sys.argv[1:4]; gh = sys.argv[4] if len(sys.argv) > 4 else ""
here = pathlib.Path(__file__).resolve().parent; b = here.parent.parent / "base" / "web"
strip = lambda s: re.sub(r"^import .*?;\n", "", re.sub(r"^export\s+", "", s, flags=re.M), flags=re.M)
js = "".join(strip((b / f).read_text()) + "\n" for f in ("fm1ports.js", "fm1pkg.js", "fm1ota.js")) + (here / "installer.js").read_text().replace("{{SHA}}", hashlib.sha256(open(fw, "rb").read()).hexdigest())
S = [("Home", "HOME", "The number, its song, and what every button does. SELECT, ALGORITHM and PRESETS turn the number, REC composes it."),
     ("Genres", "SEL", "KNOB 1 one of 8 genres, KNOB 2 one of 8 kinds in it, KNOB 3 rolls a random number of that kind."),
     ("Favorites", "LFO", "SAVE adds the big number, or takes it out. Up to 100. KNOB 1 scrolls, REC composes."),
     ("History", "LFO twice", "The last 50 songs. KNOB 1 scrolls, REC composes."),
     ("Play on top", "play a key", "KNOB 1 one of 8 tracks, KNOB 2 one of 16 sounds, KNOB 3 its level. The white keys always fit the song."),
     ("Swap", "ENV", "Other instruments for the song while it plays: KNOB 1 the track, KNOB 2 the sound, KNOB 3 its level. ENV held puts them back."),
     ("Piano roll", "SEQ", "Your own loop over the song, 16 to 64 steps. SELECT its length, PRESETS the track, ALGORITHM its sound. REC writes: step by step, or live while the song plays. With ARP on it writes the arpeggio."),
     ("Parts", "SEQ twice", "KNOB 1 goes from part to part, KNOB 2 loops 1, 2, 4 or 8 bars or the part. REC writes here too."),
     ("Arpeggio", "ARP", "Held keys one after the other, in time: direction, rate, octaves."),
     ("The song", "EDIT", "Tempo, key and swing of the song that plays. EDIT held puts them back."),
     ("After the song", "GLO", "Repeat it, or let the next one compose itself; it can stay in the genre or in the kind."),
     ("MIDI", "GLO twice", "KNOB 1 follow or send a clock, KNOB 2 the notes out over USB, KNOB 3 SEED's own sound on or off."),
     ("Channels", "GLO 3 times", "A MIDI channel for each of the eight tracks and for what you play: KNOB 1 the track, KNOB 2 its channel."),
     ("Stems", "GLO 4 times", "Scan the square with your phone: this page opens with the song, the effects, tempo, key and swing."),
     ("Stems with a loop", "GLO 4 times", "With a loop in the piano roll the dots get finer: the loop is in there too."),
     ("Tracks and punch in", "FX", "White keys 1 to 9 switch the tracks off and on, KNOB 3 sets the level of the one KNOB 1 chose. Hold 10 to 16: low pass, high pass, reverse, gate, 1/8, 1/16 and STOP, like a record."),
     ("Echo and hall", "FX twice", "How much echo, how much hall, how big the hall. The line in the bar is what the song has of its own."),
     ("Echo and pump", "FX 3 times", "The echo's time and repeats, and how far the song ducks under the kick, with what the song has of its own."),
     ("16 slots", "hold SAVE", "Song, sounds, effects and loop on the white keys. KNOB 1: the keys load, or store or erase once. SAVE closes it."),
     ("Start", "switch it on", "The name becomes the number. Any key skips it.")]
li = "".join(f'<li><span class="sd-pic" role="img" aria-label="Screen: {n}" style="background-position:{i%4*33.3333:.4f}% {i//4*25:.4f}%"></span><b>{n}</b><span class="sd-key">{k}</span><br>{html.escape(d)}</li>' for i, (n, k, d) in enumerate(S))
p = (here / "page.html").read_text()
KINDS = """<b>House:</b> deep house, tech house, progressive house, french house, tropical house, acid house, Chicago house, afro house<br><b>Techno:</b> club techno, peak time, melodic techno, Detroit, acid techno, dub techno, hypnotic, raw techno<br><b>Hard:</b> hard techno, hardstyle, industrial, gabber, schranz, hard trance, rawstyle, hardgroove<br><b>Minimal:</b> minimal techno, microhouse, clicks, deep minimal, rominimal, dub minimal, minimal tech, loops<br><b>Trance:</b> uplifting, psytrance, progressive trance, Goa, tech trance, eurotrance, darkpsy, balearic<br><b>Bass:</b> dubstep, trap, future bass, drum and bass, UK garage, breakbeat, jungle, liquid<br><b>Mainstage:</b> big room, electro house, synthwave, future house, slap house, eurodance, italo disco, complextro<br><b>Experiment:</b> free form, glitch, IDM, broken techno, drone, noise, polyrhythm, ambient techno"""
for k, v in {"KINDS": KINDS, "SCREENS": li, "SHEET": url + "seed-screens.webp", "FW": url + "seed-v0-09-firmware.zip", "PLAY": url + "seed-play.html", "SRC": url + "seed-v0-09-source.zip",
             "GITHUB": f'<p>The source code is also on <a href="{gh}" target="_blank" rel="noopener">GitHub</a>.</p>' if gh else ""}.items(): p = p.replace("{{%s}}" % k, v)
p = "\n".join(l for l in p.split("\n") if l.strip())
# the script goes in as base64: WordPress rewrites & and < inside scripts
p += f'''
<script>
/* SEED's installer, MPL-2.0, from fm1-base (Charles Vestal, Leo Kuroshita). Readable source: the source ZIP, folder web/site */
(function(){{var b=atob("{base64.b64encode(js.encode()).decode()}");var u=Uint8Array.from(b,function(c){{return c.charCodeAt(0)}});import(URL.createObjectURL(new Blob([u],{{type:"text/javascript"}})));
var o=document.getElementById("sd");function fit(){{o.style.marginLeft="0px";var r=o.getBoundingClientRect();var over=r.right+16-document.documentElement.clientWidth;if(over>0)o.style.marginLeft=-Math.min(over,Math.max(0,r.left-16))+"px"}}fit();addEventListener("resize",fit)}})();
</script>
'''
open(out, "w").write(p); print(len(p), "bytes")
