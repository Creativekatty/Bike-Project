// app_link - lets the Velo Radar app (radar_display.html) talk to the bike,
// over Bluetooth (phone) or USB (laptop). See app_link.h for the list of commands.

#include "app_link.h"
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLE2902.h>

// ---------- Bluetooth settings ----------
#define BLE_NAME        "VeloBike"   // the name the phone sees
// "Nordic UART" service - a common way to send text over Bluetooth
#define UART_SERVICE    "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
#define UART_RX         "6e400002-b5a3-f393-e0a9-e50e24dcca9e"   // app -> bike (commands)
#define UART_TX         "6e400003-b5a3-f393-e0a9-e50e24dcca9e"   // bike -> app (text lines)
#define BLE_CHUNK       20           // Bluetooth sends small packets: 20 bytes at a time

// ---------- The app's light switches ----------
bool appFrontLightsOn = false;   // headlight starts off
bool appRearLightsOn = true;     // tail lights start on

// ---------- Things this file remembers ----------
String appCommand = "";          // the command coming in from the app, letter by letter
BLECharacteristic* bleTx = nullptr;  // where we send text to the phone
bool bleConnected = false;       // is a phone connected over Bluetooth?

// Letters that arrived over Bluetooth, waiting for loop() to read them.
// (Bluetooth delivers them in the background, so they're parked here first.)
char bleInbox[128];
int bleInboxLength = 0;
portMUX_TYPE bleInboxLock = portMUX_INITIALIZER_UNLOCKED;


// ===================== Sending to the app =====================

// Send one line of text to the app, over USB and (if a phone is connected) Bluetooth
void appSend(const char* line) {
  Serial.println(line);

  if (!bleConnected) return;
  String text = String(line) + "\n";          // the app splits messages at new lines
  for (unsigned int i = 0; i < text.length(); i += BLE_CHUNK) {
    int size = min((unsigned int)BLE_CHUNK, text.length() - i);
    bleTx->setValue((uint8_t*)text.c_str() + i, size);
    bleTx->notify();                          // push this piece to the phone
  }
}


// ===================== Bluetooth =====================

// Called when a phone connects or disconnects
class ConnectionEvents : public BLEServerCallbacks {
  void onConnect(BLEServer* server) {
    bleConnected = true;
    Serial.println("Phone connected over Bluetooth");
  }
  void onDisconnect(BLEServer* server) {
    bleConnected = false;
    Serial.println("Phone disconnected - waiting for a new connection");
    BLEDevice::startAdvertising();            // let a phone find the bike again
  }
};

// Called when the phone writes a command
class CommandEvents : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* characteristic) {
    auto value = characteristic->getValue();  // the letters the phone sent
    portENTER_CRITICAL(&bleInboxLock);
    for (unsigned int i = 0; i < value.length() && bleInboxLength < (int)sizeof(bleInbox); i++) {
      bleInbox[bleInboxLength++] = value[i];
    }
    portEXIT_CRITICAL(&bleInboxLock);
  }
};

// Start Bluetooth and let phones find the bike
void appLinkBegin() {
  BLEDevice::init(BLE_NAME);
  BLEServer* server = BLEDevice::createServer();
  server->setCallbacks(new ConnectionEvents());

  BLEService* service = server->createService(UART_SERVICE);

  // Bike -> app: the phone subscribes to this to get text lines
  bleTx = service->createCharacteristic(UART_TX, BLECharacteristic::PROPERTY_NOTIFY);
  bleTx->addDescriptor(new BLE2902());

  // App -> bike: the phone writes commands here
  BLECharacteristic* rx = service->createCharacteristic(
      UART_RX, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  rx->setCallbacks(new CommandEvents());

  service->start();

  // Advertise the service, so the app can find the bike by it
  BLEAdvertising* advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(UART_SERVICE);
  advertising->setScanResponse(true);
  BLEDevice::startAdvertising();

  Serial.println("Bluetooth ready - the app can connect to \"" BLE_NAME "\"");
}


// ===================== Commands from the app =====================

// Tell the app how both light switches are set
void sendStatus() {
  char line[48];
  snprintf(line, sizeof(line), "BIKE STATUS FRONT=%d REAR=%d", appFrontLightsOn, appRearLightsOn);
  appSend(line);
}

void appLinkSendStatus() {
  sendStatus();
}

// Handle "BIKE FRONT 1" / "BIKE REAR 0" style commands.
//   prefix = "BIKE FRONT " or "BIKE REAR ",  name = "FRONT" or "REAR",  light = the switch to set
// Returns false if the command doesn't start with this prefix.
bool handleLightCommand(String command, String prefix, const char* name, bool &light) {
  if (!command.startsWith(prefix)) return false;

  String value = command.substring(prefix.length());   // the part after the prefix
  if (value == "1" || value == "0") {
    light = (value == "1");
    updateLights();                                    // show the change right away
    char line[32];
    snprintf(line, sizeof(line), "BIKE OK %s=%d", name, light);
    appSend(line);
  } else {
    appSend("BIKE ERR Light state must be 0 or 1");
  }
  return true;
}

// Work out what one full command from the app means, and do it
void handleAppCommand(String command) {
  if (command == "BIKE?") {
    sendStatus();
  } else if (command == "BIKE ALERT") {
    startAppAlert();
    appSend("BIKE OK ALERT");
  } else if (handleLightCommand(command, "BIKE FRONT ", "FRONT", appFrontLightsOn)) {
    // handled above
  } else if (handleLightCommand(command, "BIKE REAR ", "REAR", appRearLightsOn)) {
    // handled above
  } else if (command.startsWith("BIKE")) {
    appSend("BIKE ERR Unknown command");
  }
  // Anything that doesn't start with "BIKE" is ignored
}

// Add one letter to the command; a new line means the command is complete
void addCommandLetter(char c) {
  if (c == '\r') return;               // ignore the carriage-return part of a line ending
  if (c == '\n') {
    appCommand.trim();                 // remove stray spaces
    if (appCommand.length() > 0) handleAppCommand(appCommand);
    appCommand = "";
  } else if (appCommand.length() < 40) {
    appCommand += c;                   // add this letter to the command
  }
}

// Read commands from USB and from Bluetooth
void appLinkUpdate() {
  // USB (laptop)
  while (Serial.available()) {
    addCommandLetter(Serial.read());
  }

  // Bluetooth (phone): take the parked letters, then read them
  char letters[sizeof(bleInbox)];
  int count;
  portENTER_CRITICAL(&bleInboxLock);
  count = bleInboxLength;
  memcpy(letters, bleInbox, count);
  bleInboxLength = 0;
  portEXIT_CRITICAL(&bleInboxLock);
  for (int i = 0; i < count; i++) {
    addCommandLetter(letters[i]);
  }
}


// ===================== Radar frames for the app =====================

// Send one radar frame to the app, in the format its radar screen reads:
//   targets: 1, alarm: APPROACHING
//   target 1: angle -5 deg, distance 23 m, approaching, speed 41 km/h, SNR 77
// Frame data: [0] number of targets, [1] alarm, then 5 bytes per target:
//   angle (raw - 128 = degrees), distance (m), direction (1 = coming closer), speed (km/h), SNR
void appLinkRadarFrame(const uint8_t* data, int length) {
  int targets = (length >= 2) ? data[0] : 0;   // an empty frame means nothing seen
  bool alarm = (length >= 2) && data[1] != 0;
  char line[96];
  snprintf(line, sizeof(line), "targets: %d, alarm: %s", targets, alarm ? "APPROACHING" : "none");
  appSend(line);

  for (int i = 0; i < targets; i++) {
    int at = 2 + i * 5;                        // where this target's 5 bytes start
    if (at + 5 > length) break;                // frame too short - stop
    snprintf(line, sizeof(line), "target %d: angle %d deg, distance %d m, %s, speed %d km/h, SNR %d",
             i + 1, (int)data[at] - 128, data[at + 1],
             data[at + 2] == 1 ? "approaching" : "moving away",
             data[at + 3], data[at + 4]);
    appSend(line);
  }
}
