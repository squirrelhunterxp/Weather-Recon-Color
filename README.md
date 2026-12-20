# Weather Recon Color v1.0

Your town's weather on a 2.4" color touch screen, with a temperature bar that works like a traffic light and birds that fly away when the wind gets too strong.

Made for the **ThingPulse ESP8266 WiFi Color Display Kit 2.4"** (Wemos D1 mini or D1 mini Pro, ILI9341 screen with touch). Search for "ThingPulse ESP8266 WiFi Color Display Kit". The kit needs soldering.

<p>
<img src="images/photos/photo-01-main-san-francisco.jpg" width="300"> <img src="images/photos/photo-02-forecast.jpg" width="300">
</p>

## What it does
- **Your town, anywhere.** Set it up from your phone with a QR code. No coding and no API keys.
- **The bird bar.** One look tells you if it's a good time to go out: green is your good temperature range, yellow is "maybe", red is no. It turns red when gusts are too strong or rain is coming. Birds sit on the bar: 5 on a calm day, fewer as the wind picks up, none in a gale. Rain puts a roof over them.
- **Live sky:** day, night, sunrise glow, clouds, rain, snow, storms, fog and the real moon phase.
- **8 pages:** Main, 3- or 5-day Forecast, Alerts, Next 12 Hours, Wind, Sun & Moon, Outside, Settings.
- **Outside window:** the hours that fit a **bike ride, walk, run or any time outside**, for today, tomorrow and the next 5 days.
- **US weather alerts** from the National Weather Service. Big ones flash the screen.
- **Demo reel:** it plays sample weather until you set it up. Hold the bird bar 3 seconds any time to watch it again.
- **Optional beeps** on a buzzer, OFF to start.
- **°F or °C, 12 or 24 hour clock.**

## On the real board
| | | | |
|---|---|---|---|
| <img src="images/photos/photo-01-main-san-francisco.jpg" width="190"><br>Main | <img src="images/photos/photo-02-forecast.jpg" width="190"><br>5-day Forecast | <img src="images/photos/photo-03-alerts.jpg" width="190"><br>Alerts | <img src="images/photos/photo-04-next-12-hours.jpg" width="190"><br>Next 12 Hours |
| <img src="images/photos/photo-05-wind.jpg" width="190"><br>Wind | <img src="images/photos/photo-06-sun-moon.jpg" width="190"><br>Sun & Moon | <img src="images/photos/photo-07-run.jpg" width="190"><br>Outside (Run) | <img src="images/photos/photo-08-main-phoenix.jpg" width="190"><br>Main, sunny day |
| <img src="images/photos/photo-09-setup-qr.jpg" width="190"><br>Setup QR codes | <img src="images/photos/photo-10-is-this-right.jpg" width="190"><br>Is this right? | <img src="images/photos/photo-11-demo-snow.jpg" width="190"><br>Demo: snow day | <img src="images/photos/photo-13-demo-warning.jpg" width="190"><br>Demo: wind warning |

## Get started
<img src="images/setup/setup-steps.png" width="840">

1. Put the program on the board with the Arduino IDE (below).
2. Plug it in. The demo plays. Tap the screen, then press and hold the 4 crosses (touch setup, one time).
3. Scan the 2 QR codes with your phone. Type your Wi-Fi and your town or ZIP, and pick bike, walk, run or any. Tap **Save to board**.
4. The board asks **IS THIS RIGHT?** Tap **YES**.

The full **[User Guide](docs/USER-GUIDE.md)** covers setup with and without a phone, every page, the bird bar, alerts, beeps and fixes.

## Put it on the board (Arduino IDE)
1. File > Preferences > Additional boards manager URLs: `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
2. Boards Manager: **esp8266 by ESP8266 Community** (3.1.x)
3. Libraries: **Adafruit GFX Library**, **Adafruit ILI9341**, **XPT2046_Touchscreen** (Paul Stoffregen) and **ArduinoJson** (v7)
4. Open `WeatherReconColor/WeatherReconColor.ino`. Keep all the `.h` files in the same folder.
5. Tools > Board: **LOLIN(WEMOS) D1 R2 & mini** (kit with a D1 mini) or **LOLIN(WEMOS) D1 mini Pro** (kit with a D1 mini Pro). Pick the port it's on.
6. Upload.

## Touching the screen
- **Tap anywhere:** next page. Every page goes back to Main after 30 seconds.
- **Tap the strip at the very bottom:** update now.
- **Hold the bird bar 3 seconds:** demo reel.
- **Settings page:** WI-FI / TOWN (set up again), FIX TOUCH, RESET (back to the demo and the setup screen), and tap the Forecast or Sound line to change it.

## Privacy
No accounts and no tracking. Your Wi-Fi password stays on the board. Your town's location goes to the weather services so they can send your weather.

## Bugs and ideas
Open an [Issue](../../issues).

## License
Copyright (c) 2026 Squirrel Hunter XP. Free to use and change. Nobody else may sell it.
- Code: [PolyForm Noncommercial 1.0.0](LICENSE)
- Screen designs and pictures: [CC BY-NC-SA 4.0](LICENSE-ART)
- The libraries keep their own terms. See [THIRD-PARTY.md](THIRD-PARTY.md).

Weather by [Open-Meteo](https://open-meteo.com) (CC BY 4.0). US alerts from the National Weather Service. ZIP lookup by zippopotam.us. Not affiliated with or endorsed by ThingPulse, Wemos, the National Weather Service or the US military.
