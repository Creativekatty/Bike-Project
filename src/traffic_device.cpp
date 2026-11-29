// Traffic device (build with env:traffic_device) - small D1 Mini ESP32 (ESP-WROOM-32).
//
// What it does:
//   - Sends "TRAFFIC hello N" to the bike over LoRa every few seconds
//   - Prints everything it hears from the bike (the bike answers "BIKE got: ...")
//   - Anything you type in the serial monitor is sent to the bike too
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
#define LORA_BAUD     9600  // the LoRa module's serial speed (factory setting, same as the bike)
#define SEND_EVERY_MS 3000  // how often to say hello to the bike

// ---------- Things the program remembers ----------
unsigned long lastSendTime = 0;   // when we last said hello
unsigned long helloCount = 0;     // how many hellos we've sent
String fromBike = "";             // message coming in from the bike, letter by letter
String typed = "";                // text typed in the serial monitor, letter by letter


// Send one line of text to the bike
void sendToBike(String text) {
  Serial2.println(text);          // the bike reads up to the end of the line
  Serial.println("Sent: " + text);
}

// Collect letters from the bike; print each full line
void listenToBike() {
  while (Serial2.available()) {
    char c = Serial2.read();
    if (c == '\n' || c == '\r') {
      if (fromBike.length() > 0) {
        Serial.println("From bike: " + fromBike);
        fromBike = "";
      }
    } else if (fromBike.length() < 100) {
      fromBike += c;  // add this letter to the message
    }
  }
}

// Send whatever is typed in the serial monitor (press Enter to send)
void sendTypedText() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (typed.length() > 0) {
        sendToBike(typed);
        typed = "";
      }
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
  Serial.println("Traffic device ready - talking to the bike");
}

void loop() {
  // Say hello to the bike every few seconds
  if (millis() - lastSendTime >= SEND_EVERY_MS) {
    lastSendTime = millis();
    helloCount++;
    sendToBike("TRAFFIC hello " + String(helloCount));
  }

  listenToBike();   // print anything the bike says
  sendTypedText();  // send anything typed in the serial monitor
}
