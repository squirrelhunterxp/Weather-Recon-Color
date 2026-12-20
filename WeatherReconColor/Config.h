#pragma once
// =====================================================================
//  Config.h  -  Weather Recon Color v1.0  -  by Squirrel Hunter XP
//  Board: ThingPulse ESP8266 WiFi Color Display Kit 2.4" (ILI9341 + touch)
//  Arduino board setting: "LOLIN(WEMOS) D1 R2 & mini" (kit with a D1 mini)
//                     or  "LOLIN(WEMOS) D1 mini Pro" (kit with a D1 mini Pro)
//  Nothing personal goes in here: Wi-Fi, town and time zone are set on
//  the board itself (setup screen + your phone). See docs/USER-GUIDE.md.
// =====================================================================

#define TEST_NAME    "WEATHER RECON COLOR"   // name used by Report.h
#define TEST_VERSION "1.0"
#define APP_NAME     "Weather Recon Color"

// Screen + touch (ThingPulse connector board)
#define TFT_CS    D1
#define TFT_DC    D2
#define TFT_LED   D8
#define TOUCH_CS  D3
#define SCREEN_W  240
#define SCREEN_H  320
#define SCREEN_ROTATION 2   // pin header at the top

// Touch helpers
#define HOLD_MS        400
#define TOO_QUICK_MS   150
#define RELEASE_MS     120
#define HANDS_OFF_MS   500
#define CAL_MAGIC      0x5C1A
#define EEPROM_BYTES   512    // 0..31 touch, 40..55 restart catcher, 128.. settings

// Setup Wi-Fi made by the board (the QR code on the setup screen has this name in it)
#define SETUP_AP_NAME "WeatherRecon-Setup"
#define NET_UA "WeatherReconColor/1.0 (github.com/squirrelhunterxp)"

// The rain limits for the bar and the outside window (same for every activity)
#define RIDE_PR100  20      // 0.2 mm (x100)
#define RIDE_POP    60      // rain chance %

#define UPDATE_EVERY_MIN 15   // on the quarter hour :00 :15 :30 :45
#define PAGE_BACK_S      30   // pages go back to Main after 30 s
#define FLASH_S          60   // alert flash time (touch stops it)
#define QUIET_START      22   // 2200-0700: only tornado-level alerts flash
#define QUIET_END        7

#define HOLD_START_MS 3000   // hold 3 s: on the bar = demo reel, on the bottom strip = clear restart count
