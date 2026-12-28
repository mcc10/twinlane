#!/bin/sh
# Makes hydra.js again, from Hydra's own code and shim.js. Only needed after a change to shim.js or for a newer Hydra. Needs Node.
set -e; here=$(cd "$(dirname "$0")" && pwd); d=$(mktemp -d); cd "$d"; npm pack hydra-synth@1.4.0 >/dev/null 2>&1; tar xzf hydra-synth-1.4.0.tgz; cp "$here/shim.js" .; cp package/LICENSE "$here/LICENSE"
npm init -y >/dev/null; npm install esbuild@0.28.2 >/dev/null 2>&1; npx esbuild shim.js --bundle --format=iife --target=es2020 --charset=utf8 --legal-comments=inline --banner:js="// Hydra 1.4.0 (hydra-synth), by Olivia Jack and others, https://github.com/hydra-synth/hydra-synth - GNU AGPL v3, see LICENSE. Made by build.sh from Hydra's code and shim.js: change those." --outfile="$here/hydra.js"
rm -rf "$d"
