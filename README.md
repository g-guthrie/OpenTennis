# OpenTennis

Play a 3D singles match with 25 players and five courts. Choose **Original** or **New** in the pause menu. New includes live shot tuning.

## Play on desktop

On macOS, double-click `start.command`. On other systems run the following from the repository root with Python 3 and open [localhost:8600](http://localhost:8600/).

```sh
python3 -m http.server 8600 --bind 127.0.0.1
```

Move and aim with the arrow keys or WASD. Use J for flat, K for topspin, L for slice, I for lob and U for a drop shot. Hold Space to approach or H to retreat. Press Escape to pause, select players or change controls. Add `?watch` to let the computer play both sides.

## Play on iPhone

Connect the Mac and iPhone to the same trusted Wi-Fi. Double-click `start-mobile.command` on the Mac with Node 20 or later installed. Open the address it prints in Safari, enter the temporary code, and turn the phone sideways. Leave the Mac awake and the server running. This uses local HTTP. There is no public game server or App Store install.

- Drag on the left to move. The joystick appears under your thumb. Hold a shot on the right, aim in one of eight directions with the left thumb, then release the shot. Center the stick for neutral aim.
- Tap for finesse or hold for power. The ring reads charge from the game. Tap Net or Back to toggle a run. Tap the active choice again to cancel it.
- Pause to select players, change courts or switch between Original and New. In **Touch controls**, adjust size, opacity, dead zone, travel, insets and floating behavior. In New, **Levers** opens the tuning panel.
- Touch controls appear automatically on phones. Append `?mobile` to the game address to preview them on a desktop. Online opponents should run the same build.

## Tuning and gameplay

- [Full tuning reference](source/docs/tuning-reference.md) including [the 150 native tuning keys](source/docs/tuning-reference.md#native-tuning-index). The reference also describes other experimental versions and their different defaults.
- [All 652 fields in this build’s New mode](source/docs/new-mode.md) with defaults, units and ranges.
- [Shot Lab and tuning factory](source/docs/shot-lab.md) and [what decides an Original point](source/docs/what-decides.md).
- [Engine guide](source/game/README.md) and [editable native tuning data](source/packs/tuning.txt).

## Multiplayer

Run `node server/server.mjs 8080` with Node 20 or later. Set the WORD environment variable to restrict access and use HTTPS for remote connections. Both players open the same address and select **Play Online**. The first player sets the players, court and mode. The browser also supports local two-player play in two windows. Cloudflare deployment uses `wrangler.jsonc` and the WORD secret.

## Rebuild

The repository includes the browser build, so compilation is optional. To rebuild, install Emscripten and Python 3 and run `sh source/build.command` from the root. The source lives in `source/game`. The build reads `source/packs` and writes the browser files and `data/`. For native checks and the tuning factory, run the scripts under `source/tools/match` from `source/` with Clang installed.
