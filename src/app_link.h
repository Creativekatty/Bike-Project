// app_link - lets the Velo Radar app (radar_display.html) talk to the bike,
// over Bluetooth (phone) or USB (laptop). Both work at the same time.
//
// Bluetooth: the bike shows up as "VeloBike". It uses the "Nordic UART" Bluetooth service:
// the app writes commands to one characteristic and gets text lines back on another.
// (iPhone: open the app in the Bluefy browser - Safari can't do Bluetooth from a web page.)
//
// The app sends these commands (one per line):
//   BIKE?            -> bike answers "BIKE STATUS FRONT=0/1 REAR=0/1"
//   BIKE FRONT 1/0   -> white headlight on the front rings on / off
//   BIKE REAR 1/0    -> rear tail lights on / off (brake lights and turn signals still work)
//   BIKE ALERT       -> play the radar warning beeps on the bike's speaker
//
// The bike also sends every radar frame to the app, in the format its radar screen reads.

#pragma once
#include <Arduino.h>

// The app's two light switches (Finishline reads these when it sets the lights)
extern bool appFrontLightsOn;   // false = front rings off when not signalling (start-up)
extern bool appRearLightsOn;    // true  = tail lights on (start-up)

// Start Bluetooth - call this once in setup()
void appLinkBegin();

// Read commands from the app - call this every loop()
void appLinkUpdate();

// Send one line of text to the app (USB + Bluetooth), e.g. a traffic message from LoRa:
//   "TRAFFIC GREEN LIGHT 8s", "TRAFFIC YELLOW LIGHT 3s", "TRAFFIC RED LIGHT 12s",
//   "TRAFFIC CAR TURNING LEFT"
void appSend(const char* line);

// Tell the app how the light switches are set (e.g. after the buttons changed the headlight)
void appLinkSendStatus();

// Send one radar frame to the app - call this for every frame the radar sends
void appLinkRadarFrame(const uint8_t* data, int length);

// These two live in Finishline.cpp; the app link calls them
void updateLights();   // redraw every light
void startAppAlert();  // play one round of the radar warning beeps
