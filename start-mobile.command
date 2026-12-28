#!/bin/sh
# Serve to the local Wi-Fi network. This password lasts until you stop Node.
set -eu
cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
if ! command -v node >/dev/null; then
  echo "Install Node.js 20 or later to use the Wi-Fi server."
  exit 1
fi
interface=$(networksetup -listallhardwareports | awk '/Hardware Port: Wi-Fi/{getline; print $2; exit}')
HOST=$(ipconfig getifaddr "${interface:-en0}" || true)
case "$HOST" in
  192.168.*|10.*|172.1[6-9].*|172.2[0-9].*|172.3[01].*) ;;
  *) echo "Connect this Mac to a private Wi-Fi network and try again."; exit 1;;
esac
port=8623
while nc -z "$HOST" "$port" 2>/dev/null; do port=$((port+1)); done
WORD=$(node -e "console.log(require('node:crypto').randomInt(10000000,100000000))")
export HOST WORD
printf '\nOn the same Wi-Fi, open http://%s:%s/ in Safari.\nEnter %s and turn the phone sideways.\nKeep this window open. Press Control-C to stop.\n\n' "$HOST" "$port" "$WORD"
exec node server/server.mjs "$port"
