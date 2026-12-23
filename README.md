# CardCraft Studio
A block coding editor for the M5Stack Cardputer. Make a game or app and download a `.bin`.

# Decription
CardCraft Studio

Make games, apps and music players for your M5Stack Cardputer by snapping blocks together.

CardCraft Studio is a Scratch-inspired editor that runs in your browser. Design your project, try it in the preview, then put it on your Cardputer.

Features

🧩 Drag-and-drop block coding
🎨 A paint editor and image import for sprites and backdrops
📊 Variables and lists you can show on screen
🎵 Built-in sounds, plus MP3 and WAV playback from the SD card
⚡ USB flashing from Chrome or Edge
📦 Export as .bin or UIFlow2 .py, and save projects as .ccsp

Craft OS
Craft OS is the companion system for your Cardputer. Open .ccsp projects and play music from the SD card, or add new files over Wi-Fi.

Status
This project is experimental and still being tested on real hardware. Some features work only with certain export types.

## Use
Open `index.html` in Chrome or Edge. Press **Build .bin**, then install it with M5Launcher, or flash the USB version at `0x0`.

Projects are saved as `.ccsp` (CardCraft Studio Project).

## Source
`firmware/rt.ino` is the on-device player (Arduino ESP32 3.0.7, board M5Cardputer, Huge APP partition).
Libraries: M5Cardputer, M5Unified, M5GFX, ArduinoJson 7, ESP8266Audio.

## Status
Experimental. The firmware compiles but has not been tested on hardware.

## Flash and Craft OS
Press **⚡ Flash** to install over USB (needs internet for the flashing library).
**Craft OS** lists `.ccsp`, `.mp3` and `.wav` files on the SD card. `;` / `.` move, Enter opens, `` ` `` returns to the menu.
Press `W` for web import: join Wi-Fi `CardCraft` (password `cardcraft`) and open `192.168.4.1`.
