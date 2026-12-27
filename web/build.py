#!/usr/bin/env python3
"""The installer as one page, the firmware in it: web/build.py FWSC OUT"""
import sys, re, gzip, base64, hashlib, pathlib
w = pathlib.Path(__file__).parent; b = w.parent / "base" / "web"
fw = open(sys.argv[1], "rb").read()
strip = lambda s: re.sub(r"^import .*?;\n", "", re.sub(r"^export\s+", "", s, flags=re.M), flags=re.M)
js = "".join(strip((b / f).read_text()) + "\n" for f in ("fm1ports.js", "fm1pkg.js", "fm1ota.js")) + (w / "installer.js").read_text().replace("{{SHA}}", hashlib.sha256(fw).hexdigest())
js = js.replace("</script", "<\\/script")
open(sys.argv[2], "w").write((w / "page.html").read_text().replace("{{FW}}", base64.b64encode(gzip.compress(fw, 9)).decode()).replace("{{JS}}", js))
