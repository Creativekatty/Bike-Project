// Traffic device (build with env:traffic_device) - small D1 Mini ESP32 (ESP-WROOM-32)
// with an E32 LoRa module. It pretends to be a smart car intersection.
//
// What it does:
//   - Runs a traffic light: GREEN -> YELLOW -> RED -> GREEN ...
//   - Tells the bike the light over LoRa, e.g. "TRAFFIC GREEN LIGHT 8s" (8 seconds left)
//       sent right away when the light changes, then repeated every REPEAT_MS
//   - Every so often a car turns left across the bike's path:
//       "TRAFFIC CAR TURNING LEFT" (repeated a few times so the bike can't miss it)
//   - Prints everything the bike answers ("BIKE got: ...") and whether the bike is in range
//   - Type in the serial monitor to send your own messages, or these shortcuts:
//       g = green light now, y = yellow light now, r = red light now, l = car turning left
//
// Messages the bike receives (one per line):
//   TRAFFIC GREEN LIGHT <seconds left>s
//   TRAFFIC YELLOW LIGHT <seconds left>s
//   TRAFFIC RED LIGHT <seconds left>s
//   TRAFFIC CAR TURNING LEFT
//
// Wiring (E32-915T20D LoRa module -> D1 Mini ESP32):
//   VCC -> 3V3, GND -> GND
//   TXD -> LORA_RX_PIN, RXD -> LORA_TX_PIN
//   M0 -> LORA_M0_PIN, M1 -> LORA_M1_PIN (or both straight to GND), AUX not used
// Attach the antenna BEFORE powering the module.

#include <Arduino.h>

// ---------- Pins (change these to match your wiring) ----------
#define LORA_RX_PIN   16   // LoRa module TXD -> this pin (we receive here)
#define LORA_TX_PIN   17   // LoRa module RXD -> this pin (we send here)
#define LORA_M0_PIN   25   // LoRa M0 (-1 if M0 is wired straight to GND)
#define LORA_M1_PIN   26   // LoRa M1 (-1 if M1 is wired straight to GND)

// ---------- Settings ----------
#define LORA_BAUD       9600   // the LoRa module's serial speed (factory setting, same as the bike)
#define GREEN_MS        15000  // how long the light stays green
#define YELLOW_MS       4000   // how long it stays yellow
#define RED_MS          15000  // how long it stays red
#define REPEAT_MS       2000   // repeat the current light this often (in case the bike missed it)
#define LEFT_TURN_AT_MS 5000   // a car turns left this long into every other green light
#define LEFT_TURN_SENDS 3      // send "car turning left" this many times...
#define LEFT_TURN_GAP_MS 700   // ...this far apart
#define BIKE_LOST_MS    10000  // no answer from the bike for this long = bike out of range

// ---------- The traffic light ----------
#define LIGHT_GREEN   0
#define LIGHT_YELLOW  1
#define LIGHT_RED     2
const char* LIGHT_NAMES[] = {"GREEN", "YELLOW", "RED"};
const unsigned long LIGHT_TIMES[] = {GREEN_MS, YELLOW_MS, RED_MS};

// ---------- Things the program remembers ----------
int light = LIGHT_GREEN;            // which light is on
unsigned long lightStart = 0;       // when it came on
unsigned long lastLightSend = 0;    // when we last told the bike about it
int greenCount = 0;                 // how many green lights so far (left turn on every other one)
bool leftTurnDone = false;          // already did the left turn this green?
int leftTurnSendsLeft = 0;          // "car turning left" messages still to send
unsigned long lastLeftTurnSend = 0; // when the last one was sent
unsigned long lastBikeReply = 0;    // when the bike last answered
bool bikeInRange = false;           // has the bike answered recently?
String fromBike = "";               // message coming in from the bike, letter by letter
String typed = "";                  // text typed in the serial monitor, letter by letter


// Send one line of text to the bike
void sendToBike(String text) {
  Serial2.println(text);            // the bike reads up to the end of the line
  Serial.println("Sent: " + text);
}

// Tell the bike which light is on and how many seconds are left
void sendLight() {
  unsigned long elapsed = millis() - lightStart;
  unsigned long left = LIGHT_TIMES[light] > elapsed ? LIGHT_TIMES[light] - elapsed : 0;
  int secondsLeft = (left + 999) / 1000;   // round up
  sendToBike(String("TRAFFIC ") + LIGHT_NAMES[light] + " LIGHT " + secondsLeft + "s");
  lastLightSend = millis();
}

// Switch to a light (and tell the bike right away)
void setLight(int newLight) {
  light = newLight;
  lightStart = millis();
  if (light == LIGHT_GREEN) {
    greenCount++;
    leftTurnDone = false;
  }
  sendLight();
}

// A car turns left across the bike's path
void startLeftTurn() {
  leftTurnSendsLeft = LEFT_TURN_SENDS;
  lastLeftTurnSend = 0;
}

// Run the traffic light and the left-turning car
void updateTraffic() {
  unsigned long now = millis();

  // Time for the next light?
  if (now - lightStart >= LIGHT_TIMES[light]) {
    setLight((light + 1) % 3);       // GREEN -> YELLOW -> RED -> GREEN
  } else if (now - lastLightSend >= REPEAT_MS) {
    sendLight();                     // remind the bike
  }

  // Every other green light, a car turns left a few seconds in
  if (light == LIGHT_GREEN && !leftTurnDone && greenCount % 2 == 0
      && now - lightStart >= LEFT_TURN_AT_MS) {
    leftTurnDone = true;
    startLeftTurn();
  }

  // Send the "car turning left" messages, spaced out
  if (leftTurnSendsLeft > 0 && now - lastLeftTurnSend >= LEFT_TURN_GAP_MS) {
    sendToBike("TRAFFIC CAR TURNING LEFT");
    lastLeftTurnSend = now;
    leftTurnSendsLeft--;
  }
}

// Collect letters from the bike; print each full line
void listenToBike() {
  while (Serial2.available()) {
    char c = Serial2.read();
    if (c == '\n' || c == '\r') {
      if (fromBike.length() > 0) {
        Serial.println("From bike: " + fromBike);
        fromBike = "";
        lastBikeReply = millis();
        if (!bikeInRange) {
          bikeInRange = true;
          Serial.println("*** Bike is in range ***");
        }
      }
    } else if (fromBike.length() < 100) {
      fromBike += c;  // add this letter to the message
    }
  }

  if (bikeInRange && millis() - lastBikeReply > BIKE_LOST_MS) {
    bikeInRange = false;
    Serial.println("*** Bike out of range (no answer) ***");
  }
}

// Serial monitor: shortcuts g / y / r / l, or type any message and press Enter
void handleTyped() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (typed.length() == 0) continue;
      if (typed == "g") setLight(LIGHT_GREEN);
      else if (typed == "y") setLight(LIGHT_YELLOW);
      else if (typed == "r") setLight(LIGHT_RED);
      else if (typed == "l") startLeftTurn();
      else sendToBike(typed);
      typed = "";
    } else if (typed.length() < 50) {
      typed += c;
    }
  }
}


void setup() {
  Serial.begin(115200);
  delay(500);

  // M0 and M1 LOW = normal send/receive mode
  if (LORA_M0_PIN >= 0) { pinMode(LORA_M0_PIN, OUTPUT); digitalWrite(LORA_M0_PIN, LOW); }
  if (LORA_M1_PIN >= 0) { pinMode(LORA_M1_PIN, OUTPUT); digitalWrite(LORA_M1_PIN, LOW); }
  delay(100);  // give the module a moment to switch mode

  Serial2.begin(LORA_BAUD, SERIAL_8N1, LORA_RX_PIN, LORA_TX_PIN);
  Serial.println("Traffic intersection ready - talking to the bike");
  Serial.println("Type g / y / r = change the light, l = car turning left");
  setLight(LIGHT_GREEN);
}

void loop() {
  updateTraffic();  // run the light, send it to the bike
  listenToBike();   // print anything the bike says
  handleTyped();    // shortcuts / messages typed in the serial monitor
}
