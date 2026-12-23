# CardCraft Studio

Make games and apps for the M5Stack Cardputer by snapping blocks together, like in Scratch. Build in your browser, try it in the preview, then run it on your Cardputer.

> **Experimental:** not yet fully tested on real hardware.

## What you need
- An M5Stack Cardputer (motion blocks need the ADV)
- A computer with Chrome or Edge
- A USB data cable
- A FAT32 SD card for Craft OS, songs and pictures
- Internet for flashing from the browser

## Make your first project
1. Open `index.html`.
2. Drag blocks into the workspace. Start with **when green flag clicked**.
3. Press **Run** to try it in the preview.
4. Press **Save .ccsp** to keep your project. **Open** loads it again.

You can also pick a starting point from **Examples**.

## Sprites and backdrops
- **+ Sprite** adds a sprite and **✕** deletes it.
- **Edit look** lets you paint or import costumes and backdrops.
- Set x, y, size and direction under the preview.
- x runs from -240 to 240 and y from -180 to 180. The middle is 0, 0.

## Variables and lists
Variables and lists appear as boxes on the screen. Drag them where you want in the preview, or use the show and hide blocks.

## Sounds
Type one of these into a play sound block:
`coin`, `jump`, `laser`, `hit`, `win`, `lose`, `powerup`, `alarm`, `click`

For your own music, type a filename such as `song.mp3` and put the file in the `CraftOS` folder. **Sounds** converts other audio, such as OGG, to WAV. SD card sounds don't play in the preview.

## Put it on your Cardputer

### Flash over USB
Plug in the Cardputer, press **⚡ Flash** and choose:
- **Install Craft OS**
- **Flash this project** to run your app on its own
- **Flash chosen .bin** to install any Cardputer `.bin`

Flashing replaces what's on the device. If it won't connect, hold **G0** while plugging it in.

### Manual download
- **Craft OS .bin** or **Project .bin:** flash at address `0x0`, or try installing with M5Launcher
- **UIFlow2 .py:** for UIFlow2. It handles green-flag scripts, basic logic, screen drawing and sounds, but not sprites or lists. Songs must be WAV.

## Craft OS
1. Install Craft OS.
2. Make a folder called `CraftOS` on your SD card.
3. Copy your `.ccsp` projects into it.
4. Insert the card and turn on the Cardputer.

Your apps are listed on the home screen, with **Settings** at the bottom.

| Key | Action |
|---|---|
| `;` | Up |
| `.` | Down |
| `/` or Enter | Open |
| `,` | Back |
| `` ` `` | Leave an app |
| G0 | Rotate the screen while an app runs |

You don't need to hold Fn. If an app uses the G0 block, G0 won't rotate the screen.

### Settings
- **Wi-Fi network:** pick your network and type the password. It's saved for next time.
- **Upload over my Wi-Fi:** open the address shown on the Cardputer from a device on the same network.
- **Upload with hotspot:** join `CraftOS` (password `craftos123`), then open the address shown.
- **Volume, Brightness and About**

## Not supported yet
Clones, pen blocks, gliding, pointing towards a sprite, custom blocks and the backdrop-switch event.

## Troubleshooting
- **App won't open:** save it again as `.ccsp` in the latest Studio.
- **No apps listed:** check the folder name and that the card is FAT32.
- **Song won't play:** check that the filename matches exactly.
- **App fails with big pictures:** use smaller images or fewer of them.

## For developers
The device firmware is in `firmware/rt.ino`. It uses Arduino ESP32 3.0.7, the M5Cardputer board and the Huge APP partition, with M5Cardputer, M5Unified, M5GFX, ArduinoJson 7 and ESP8266Audio.
