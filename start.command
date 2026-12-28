#!/bin/sh
# Double-click to play on this Mac. Close this window to stop.
cd "$(dirname "$0")"
port=8600
while nc -z 127.0.0.1 $port 2>/dev/null; do port=$((port + 1)); done
(sleep 1; open "http://localhost:$port/") &
if command -v node >/dev/null; then HOST=127.0.0.1 exec node server/server.mjs $port; fi
exec python3 -m http.server $port --bind 127.0.0.1    # all but Play Online
