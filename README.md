# CardCraft Studio
A block coding editor for the M5Stack Cardputer. Make a game or app and download a `.bin`.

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
