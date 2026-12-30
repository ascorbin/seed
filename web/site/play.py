#!/usr/bin/env python3
"""The browser version for the page on owimahn.de: in English, without what the page around it says already, nothing loaded from elsewhere:
web/site/play.py BUILT_INDEX.html OUT.html"""
import re, sys
s = open(sys.argv[1]).read()
def r(a, b, n=1):
    global s
    assert s.count(a) >= n, a; s = s.replace(a, b)
r('>GLOBAL</button>', '>GLO</button>'); r('<html lang="de">', '<html lang="en">')
s = re.sub(r'<title>.*?</title>\n<meta name="claude:search".*?>\n', '<title>SEED in the browser</title>\n<meta name="robots" content="noindex">\n', s, flags=re.S)
s = re.sub(r'<link rel="stylesheet" href="https://fonts[^>]*>\n', '', s); s = re.sub(r'<h1>.*?</h1>\n', '', s); s = re.sub(r'<ul><li><b>Zahl:.*?</ul>\n', '', s, flags=re.S)
for a, b in {
    'Bildschirm: die Zahl und die Timeline des Songs': 'Screen: the number and the timeline of the song', 'Ton einschalten': 'Switch it on', 'Klaviatur mit 27 Tasten': 'Keyboard with 27 keys',
    'Zahl eintippen (nur hier im Browser)': 'Type a number', '0 bis 999999999': '0 to 999999999', '<button>Komponieren</button>': '<button>Compose</button>',
    'So, wie der Song gerade eingestellt ist: mit deinen Klängen aus ENV und Tempo, Tonart und Swing aus EDIT.': 'The song as it is set now, with your sounds from ENV and your tempo, key and swing from EDIT. YOU is your loop from the piano roll (SEQ twice). All stems together are about 400 MB.',
    'aria-label="Fortschritt"': 'aria-label="Progress"', 'Alle Stems': 'All stems', 'Der Song wird gerade noch komponiert.': 'The song is still being composed.', 'MIDI gespeichert.': 'MIDI saved.',
    ' kommt in diesem Song nicht vor.': ' is not in this song.', ' wird berechnet …': ' is being worked out …', 'Jetzt speichern.': 'Saving.', "'Gespeichert.'": "'Saved.'", 'Nicht gespeichert.': 'Not saved.',
    'Die Datei ist für diese App zu groß. Nimm die Spuren einzeln.': 'The file is too large. Take the layers one by one.', 'Bitte kurz warten und noch einmal versuchen.': 'Please wait a moment and try again.',
    'Hier lässt sich nichts speichern. Öffne die Seite in einem Browser am Computer.': 'Nothing can be saved here. Open the page in a browser on a computer.', 'Dieser Browser kann SEED nicht starten: ': 'This browser cannot run SEED: '}.items(): r(a, b)
left = [s[max(0, i - 30):i + 20] for i, c in enumerate(s) if c in 'äöüßÄÖÜ']; assert not left, left
open(sys.argv[2], 'w').write(s)
