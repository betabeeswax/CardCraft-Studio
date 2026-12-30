# CardCraft Studio + Craft OS

**Make your own games, apps and animations for the M5Stack Cardputer by snapping blocks together.**

CardCraft Studio is a Scratch-inspired block editor that runs in your browser. Build a project, try it in the preview, then send it to your Cardputer. Craft OS is the companion system that keeps all your apps on one SD card.

> **Beta:** tested in a browser, but not yet fully tested on real Cardputer hardware.

## What you can do
- 🧩 **Code with blocks:** movement, looks, sound, events, control, sensing, maths, variables, lists and Cardputer hardware
- 🐉 **Create characters:** 72 library sprites, or paint and import your own
- 🌌 **Set the scene:** 20 library backdrops, plus your own pictures
- 🎵 **Add sound:** 30 built-in sounds and short imported clips (about 100 seconds in total)
- 📊 **Show data:** drag variable and list boxes around the screen
- 🎮 **Try a game:** Catch the Stars and Reaction Timer are included
- 💾 **Keep projects:** save `.ccsp` files or use the project home screen
- 🌙 **Work your way:** dark mode, big preview and offline use
- ☁️ **Sync online:** sign in on the website to use your projects on other devices

## Get started
1. Press **New project**.
2. Drag in **when green flag clicked** and add blocks under it.
3. Press **Run** to try it, and press the same button to stop.
4. Send it to your Cardputer.

## Put it on your Cardputer
Use Chrome or Edge on a computer with a USB data cable.

| Button | What it does |
|---|---|
| **Send to Cardputer** | Flashes your project. This **replaces the current firmware**, and you're asked to confirm. |
| **Send to Craft OS** | Copies your project to the SD card over USB. Keep Craft OS on its home screen. |
| **Flash** | Installs Craft OS, flashes a `.bin` file, or offers Wi-Fi sending |
| **Manual download** | Gives you a `.bin` or a UIFlow2 `.py` file |

UIFlow2 export supports only basic blocks.

## Craft OS
1. Install it using **Flash**.
2. Insert a FAT32 SD card. Apps live in the `CraftOS` folder.
3. Choose an app and press Enter.

| Key | Action |
|---|---|
| `;` / `.` | Up / down |
| Enter or `/` | Open |
| `,` | Back |
| `` ` `` | Leave an app |
| `del` | Delete an app (asks first) |

In **Settings** you can connect to Wi-Fi, upload apps from a browser, and change volume and brightness. The web page also lets you rename and delete apps.

## Accounts
Accounts work on the hosted website. There is no password reset or email check yet, so keep your password safe and save copies of important projects.

## Not supported yet
Clones, pen blocks, gliding, pointing towards a sprite, custom blocks and Bluetooth audio.

## For developers
- `public/`: the web app
- `src/worker.js`: accounts and project sync (Cloudflare Workers + D1)
- `firmware/rt.ino`: Craft OS and the project player
- `SETUP.md`: how to publish your own copy
