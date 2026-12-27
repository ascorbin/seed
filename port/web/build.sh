#!/bin/sh
# SEED as one page: build/web/index.html (needs clang and wasm-ld)
set -eu
cd "$(dirname "$0")/../.."
mkdir -p build/web
clang --target=wasm32 -O2 -DEM_EXPORT -ffast-math -fno-finite-math-only -nostdlib -mbulk-memory -Wno-empty-body -Wl,--no-entry -Wl,--export-memory -Wl,-z,stack-size=65536 -o build/edmmachine.wasm core/*.c port/web/web.c
python3 -c "import base64,gzip; p=open('port/web/page.html').read(); open('build/web/index.html','w').write(p.replace('@@WASM@@', base64.b64encode(open('build/edmmachine.wasm','rb').read()).decode()))"
ls -l build/web/index.html
