#!/bin/bash
# The links to Blender and Godot, with the real programs. bridge.sh <TwinlaneAppTests> <godot>; needs python3 with bpy
here=$(cd "$(dirname "$0")/.." && pwd); t=$(mktemp -d); "$1" --bridge 45 > "$t/tl.txt" 2>&1 & s=$!
for i in $(seq 100); do grep -q ready "$t/tl.txt" && break; sleep 0.1; done
python3 "$here/Tests/bridge_blender.py" "$here/Blender/twinlane_blender.py" 2>&1; b=$?
cp -r "$here/Tests/godot" "$t/g"; cp "$here/Godot/twinlane.gd" "$t/g"; "$2" --headless --path "$t/g" 2>&1 | grep -v "^$"; g=${PIPESTATUS[0]}
wait $s; cat "$t/tl.txt"; grep -q "code heard 1 hits" "$t/tl.txt" || { echo "FAIL: the event from Godot did not reach the code once"; exit 1; }; exit $((b + g))
