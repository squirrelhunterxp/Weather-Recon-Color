# Weather Recon Color v1.0 – User Guide

Your town's weather on a 2.4" color touch screen. It updates every 15 minutes, shows US weather alerts, and tells you with one look whether it's a good time to go outside.

**The board:** ThingPulse ESP8266 WiFi Color Display Kit 2.4" (Wemos D1 mini or D1 mini Pro, ILI9341 screen with XPT2046 touch). It runs from a USB power supply and stays plugged in.
**Optional:** a small 3.3 V buzzer for beeps (section 8).

---

## 1. Touching the screen

| Do this | Where | What happens |
|---|---|---|
| Tap | anywhere | next page |
| Tap | the strip at the very bottom (it shows "upd" and the time) | update now |
| Hold 3 seconds | the bird bar (the bar the birds stand on) | demo reel |
| Hold 3 seconds | the strip at the very bottom | clear the restart count (section 10) |

Every page goes back to Main after 30 seconds.

---

## 2. First setup (with a phone)

<img src="../images/setup/setup-steps.png" width="840">

1. **Plug the board in.** It shows **Not set up yet**, then plays the demo. The strip at the very bottom says **TAP TO SET UP**.
2. **Tap the screen.** The first time, a cross shows up in each corner, one at a time. **Press and hold each cross until it says LET GO.** A fingernail works best. This teaches the board where your finger is. It's done once and saved.
3. **The setup screen** shows 2 QR codes:
   - Scan the **left code (1 JOIN WI-FI)** with your phone camera. Your phone joins the board's own Wi-Fi, **WeatherRecon-Setup**. It has no password.
   - Scan the **right code (2 OPEN PAGE)**. The setup page opens. Many phones open it by themselves right after the first code. If not, open a browser and go to **192.168.4.1**.
4. **On the setup page:**
   - **Your Wi-Fi:** tap your network or type its name. The board only works on **2.4 GHz** Wi-Fi, not 5 GHz.
   - **Wi-Fi password:** leave it blank if your Wi-Fi has none.
   - **Your town or ZIP:** for example `Springfield IL` or `62701`. Add the state when more than one town has the same name. Outside the US, just type the town name.
   - **What do you do outside?** Bike ride, Walk, Run or Any time outside. This sets the colors of the bird bar (section 4).
   - **Units:** °F and mph, or °C and km/h. **Clock:** 12 hour (4:25p) or 24 hour (1625). **Forecast page:** 3 or 5 days.
   - **Fort Drum, NY post status:** leave it off unless you live near Fort Drum.
5. Tap **Save to board**.
6. **Look at the board.** It says **Joining Wi-Fi...**, then **Finding your town...**, then asks **IS THIS RIGHT?**
   - Tap **YES**. It saves everything, sets your time zone from the town, and restarts with your town at the top.
   - Tap **NEXT MATCH** if it found the wrong Springfield.
   - Tap **START OVER** to type the town again.
7. If the Wi-Fi name, password or town was wrong, the setup screen comes back. Join WeatherRecon-Setup again and reload the page: it says what went wrong.

The Wi-Fi, town and time zone stay saved, even after unplugging. You never have to do this again unless you move.

---

## 3. Setup WITHOUT a phone

### A laptop or tablet
Any device with Wi-Fi and a web browser works the same as a phone:
1. Open its Wi-Fi list and join **WeatherRecon-Setup**.
2. Open a browser and go to **http://192.168.4.1**
3. Fill in the page and continue from step 5 above.

### Change the town over USB
Once the Wi-Fi is set up, you can change the town from a computer:
1. Plug the board into the computer and open the Arduino IDE **Serial Monitor** (115200 baud, "New Line").
2. Type `town Springfield IL` (or a ZIP) and press Enter. It takes the first match, saves it and restarts.

Other commands: `help`, `restarts clear`.

---

## 4. The bird bar (Main page)

The bar under the sky is a traffic light for going outside. The colored strip under it shows your zones, and the fill shows the temperature right now.

| Color | Means (Bike ride) |
|---|---|
| **Green** | your good range (55 to 75 °F) |
| **Yellow** | close: a bit cool (45 to 55) or getting hot (75 to 80) |
| **Flashing yellow** | errands only (42 to 45) |
| **Red** | too cold (under 42) or too hot (the red line, 80 and up) |

The other activities move the zones: **Walk** 40 to 85, **Run** 45 to 75, **Any** 45 to 85.

**The whole bar turns red**, with the reason written under it, when:
- gusts reach your limit (25 mph for Bike and Run, 30 for Walk and Any), or
- rain or snow is coming in the next 2 hours.

**The birds count the wind** (the worst gust now or in the next 2 hours):

| Gusts | Birds |
|---|---|
| under 7 mph | 5, spread out (sometimes a hawk or eagle takes a spot) |
| 7 to 15 | 4 |
| 15 to 20 | 3, spread out |
| 20 to 30 | 3, huddled |
| 30 to 40 | 2 |
| 40 to 50 | 1 |
| 50 and up | none: they're gone |

When it's raining, a roof goes over the bar and the birds huddle under it.

---

## 5. The pages (tap to go to the next one)

1. **Main:** your town, the live sky with the temperature, sunrise and sunset, the bird bar, the weather, high and low, wind and gusts, alerts, rain or snow coming, tomorrow, and US holidays.
2. **Forecast:** 3 or 5 days with a picture, high / low, rain chance and the strongest gust (red when it's over your limit).
3. **Alerts:** US weather alerts from the National Weather Service. Outside the US this page says so.
4. **Next 12 Hours:** a temperature line in your zone colors, with rain and snow chance bars under it (white bars = snow).
5. **Wind:** an arrow showing which way the wind blows, wind and gusts, how many birds that means, and the gusts for the next 12 hours with your limit as a dotted line.
6. **Sun & Moon:** sunrise, sunset, hours of daylight, whether tomorrow is longer or shorter, the moon phase and the days to the next full moon.
7. **Outside (RIDE / WALK / RUN / OUTSIDE):** today and tomorrow's good hours, 5 squares for the next 5 days (filled = a good day), and a line that tells you when to go.
8. **Settings:** what's saved, plus the buttons in section 7.

---

## 6. The demo reel

<img src="../images/setup/demo-hold-the-bar.png" width="420">

Hold the bird bar for 3 seconds. The strip at the very bottom turns orange and says **DEMO** with the scene name. It plays 7 made-up scenes, 5 seconds each: snow day, rain day, a very windy day, a high wind warning, a summer day, the outside page, and a too-hot day.
- Tap = next scene. Hold anywhere = stop.
- It goes back to your real weather by itself. Real updates wait until it's done.
- Before the board is set up, the demo plays over and over.

---

## 7. Settings page

| Line or button | What it does |
|---|---|
| **Forecast** line | tap = switch between 3 and 5 days |
| **Sound** line | tap = beeps ON or OFF (plays a test chirp when turned on) |
| **WI-FI / TOWN** | the setup screen again, to change the Wi-Fi, town, activity, units or clock. Your saved values are filled in; leave the password blank to keep it. **CANCEL** goes back. |
| **FIX TOUCH** | do the 4 crosses again, if taps land in the wrong place |
| **RESET** | forget the Wi-Fi, town and all settings. It asks first. The board goes back to the demo and TAP TO SET UP. The touch setup is kept. Use this before giving the board away. |

---

## 8. Beeps (optional buzzer)

<img src="../images/setup/buzzer-wiring.png" width="420">

Wire a small buzzer: **+ to D0**, **- to GND**. A 3.3 V passive piezo works best; an active buzzer works too. Then go to **Settings** and tap the **Sound** line so it says ON. Sound starts OFF.

It beeps only when something changes, never on taps or regular updates:

| What | Sound |
|---|---|
| New tornado-level alert | siren (even at night) |
| New warning | 3 long beeps |
| New watch | 2 beeps |
| Gusts go over your limit | 1 low beep |
| Rain or snow starting within 2 hours | 2 short high beeps |
| Wi-Fi lost | 1 low beep |
| Setup saved / setup failed | happy chirp / low buzz |

It's quiet from 2200 to 0700, except for tornado-level alerts.

---

## 9. Alerts

- Alerts come from the National Weather Service, so they work in the **US only**.
- Lake, boat, beach and sea alerts are left out.
- When a new **big** warning or watch comes in (tornado, hurricane, blizzard, ice storm, winter storm, severe thunderstorm, flash flood, anything "Extreme", or a high wind warning with gusts near 50 mph), the board jumps to the Alerts page and flashes for 60 seconds. Tap to stop the flash. From 2200 to 0700 only tornado-level alerts flash.
- When two alerts are the same level, a wind alert goes on top.

---

## 10. The bottom strip

| It shows | Means |
|---|---|
| `upd 0945` | the time of the last update |
| `UPDATING...` | getting new weather now |
| `NO WI-FI 0:12` (red) | the Wi-Fi is down, and for how long. It keeps trying. |
| `TAP TO SET UP` (orange) | not set up yet |
| `DEMO ...` (orange) | the demo reel is playing: made-up weather |
| small orange `R1 CRASH 1826` on the right | the restart catcher: the board restarted on its own (1 time, a crash, at 1826). Hold the strip 3 seconds to clear it. Please mention it in a bug report. |

---

## 11. Fixes

| Problem | Try this |
|---|---|
| Taps land in the wrong place | Settings > FIX TOUCH |
| Can't find WeatherRecon-Setup | The setup screen must be showing. Tap the screen first, or Settings > WI-FI / TOWN. |
| "Couldn't join that Wi-Fi" | Check the name and password. 2.4 GHz only. |
| "Town not found" | Use the ZIP, or add the state: `Springfield IL` |
| Wrong time | The time zone comes from the town. Set the town again. |
| Screen is upside down | Change `SCREEN_ROTATION` in Config.h (0 to 3) and upload again. |
| Moving or giving it away | Settings > RESET |
