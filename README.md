# CardCraft Studio
Scratch-style block coding for the M5Stack Cardputer. Make games and apps in your browser, then run them on their own or with **Craft OS**.

## Studio (`public/index.html`)
- Drag-and-drop blocks, sprites, paint and image import
- Variables and lists as boxes you can drag on the preview
- Built-in sounds, and Sound blocks that play MP3/WAV from the SD card
- **Flash**: install Craft OS, flash your project, or flash any Cardputer `.bin` (Chrome or Edge, internet needed)
- **Manual download**: Craft OS `.bin`, project `.bin` (M5Launcher, or address `0x0`), or UIFlow2 `.py`
- Projects are saved as `.ccsp`

## Craft OS
- The home screen lists the apps in the `CraftOS` folder on a FAT32 SD card, then **Settings**
- `;` up, `.` down, `/` or Enter open, `,` back (no fn needed). `` ` `` leaves an app
- Settings: Wi-Fi network (saved), upload over your Wi-Fi or a hotspot (`CraftOS` / `craftos123`), volume, brightness, About
- To add apps by browser, open the address shown on the screen
- Sound files used by an app's Sound blocks also go in `CraftOS`

## Status
Experimental: not yet tested on hardware. Firmware source is in `firmware/`.

## Download
`CraftOS.bin` is the ready-made Craft OS. Flash it at address `0x0`.

## New
- Sprite library, Scratch-style variable and list boxes
- Imported sounds are compressed (8 kHz mono) and built into the project `.bin`, about 100 seconds in total
- The Craft OS web page can upload, rename and delete apps
- Copy sprite, sound space meter, Ctrl+S to save
- Craft OS shows the battery level and remembers your last app
- Two ready-made games (Examples menu); copies are in `CraftOS/` for your SD card
- 72 library sprites, 20 backdrops and 30 built-in sounds
- Block: "last key pressed was ...?"
- Simpler top bar, welcome guide, new app list in Craft OS (del deletes an app)

## Home, sending and accounts
- Home screen with your projects (kept in the browser, works offline)
- **Send to Cardputer** flashes your project (replaces the firmware). **Send to Craft OS** copies the `.ccsp` over USB or Wi-Fi
- To put the site online and turn on sign in, see `SETUP.md`
