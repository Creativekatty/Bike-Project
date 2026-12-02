<div align="center">

# 💖✨ HEY KATTY — READ ME FIRST ✨💖

### 🎀 Bike Project Status Update 🎀

**Last updated: Nov 29, 2026** 🗓️

![finishline](https://img.shields.io/badge/Finishline-on%20the%20bike%20💅-c71585)
![lights](https://img.shields.io/badge/lights%20%2B%20buttons%20%2B%20speaker-working%20✨-ff1493)
![imu](https://img.shields.io/badge/IMU-working%20🧭-ff69b4)
![app](https://img.shields.io/badge/app-live%20on%20GitHub%20Pages%20📱-db7093)
![bluetooth](https://img.shields.io/badge/Bluetooth-not%20connected%20yet%20👀-ffb6c1)

</div>

---

## 🌸 TL;DR (read just this if your brain is full)

| | What | Status |
|---|---|---|
| 🟢 | **Finishline** (the finished bike program) | On the bike and running ✨ |
| 🟢 | **Front + rear lights, buttons, speaker** | **Working** |
| 🟢 | **IMU** (brake light + crash detection) | **Working** — reads clean data, brake light reacts |
| 🟢 | **App** (Velo Radar) | **Live** with a real map of Greensboro / NC A&T |
| 🟡 | **Bluetooth to the iPhone** | Bike says it's ready, but **VeloBike hasn't shown up on the phone yet** |
| 🟡 | **Radar** | Built into Finishline, but **not tested with a real car yet** |
| 🟡 | **LoRa** | Bike listens; **two-way test not done yet** |
| 🟡 | **Traffic device** (D1 Mini) | Code ready — **needs the CP2102 USB driver** before it can upload |
| ⚪ | **GPS** | Built into the board — **not coded yet** |

> 💡 **Next tiny step:** get **VeloBike** to show up in **Bluefy** (see the 📱 App section). Just that one thing. 💕

---

## 🏁 Finishline — the finished bike program

**File:** `src/Finishline.cpp` (+ `src/app_link.cpp` for the app) · **Env:** `Finishline` (it's the **default** — just press Upload)

| 🎀 You do / the bike feels | 💡 What happens |
|---|---|
| Press **left** | Front-left + rear-left blink **amber**, speaker goes **tick… tock** |
| Press **right** | Front-right + rear-right blink amber, tick… tock |
| Press the same button again | That signal turns off |
| Hold **both** buttons | **Horn** 📣 |
| **Tap both** buttons **3× quickly** | **White front lights** on / off 🔦 |
| Riding | Rear = **dim red** tail lights |
| **Slowing down** | Rear **strobes** bright red, then stays **solid bright red** 🛑 |
| **Stopped** (1.5 s still) | Rear = **steady bright red** |
| Bike tips **> 45°** while moving | **Every light flashes amber fast** + prints `bike crashed` 🚨 |
| Car coming up behind (radar) | **beep-beep-beep**, faster the closer it gets 🚗 |
| **Parked 30 s** | 🌈 **Rainbow idle mode** on every ring |
| LoRa message arrives | Prints `Traffic device: …` and answers `BIKE got: …` |

> ⚠️ **Keep the bike still for 1 second after power-up** — it measures which way is "down" (for the brake light + crash detection).

**Three different sounds, so you always know which is which:** horn = long tone · radar = beep-beep-beep · blinker = single ticks

**Settings you can change** are at the top of `Finishline.cpp` (brightness, blink speed, brake strobe, crash angle, idle delay, radar range…). Each one has a comment. 🫶

---

## 📱 App — Velo Radar (`radar_display.html`)

**🔗 Open it here:** `https://creativekatty.github.io/Bike-Project/radar_display.html`

- 🗺️ **Real street map** (OpenStreetMap, dark style) — starts on **NC A&T**, then **follows your phone's GPS**
- 🏎️ Speed box shows your **real GPS speed**
- 💡 **Front lights** toggle = white headlight · **Back lights** toggle = tail lights on/off (brake + blinkers still work)
- 🚗 Radar targets from the bike show on the map
- 🔔 Approach alert can beep the **bike's speaker**

**On the iPhone:**
1. Install **Bluefy** from the App Store (Safari can't do Bluetooth from a web page)
2. Open the link above **in Bluefy**
3. Tap **Connect bike controller** → pick **VeloBike** (from Bluefy's popup — it **won't** be in iPhone Settings → Bluetooth)
4. Allow **location** so the map follows you

**👀 Not working yet:** VeloBike didn't show up on the phone. To check:
- [ ] iPhone **Settings → Bluefy → Bluetooth** is **on**
- [ ] Bike is powered and running **Finishline** (it prints `Bluetooth ready … "VeloBike"`)
- [ ] Stand close to the bike · close Bluefy fully and reopen
- [ ] Still nothing? Plug the bike into the PC — it prints `Phone connected over Bluetooth` when the phone connects

**Still sample data in the app:** ride history, distance, directions, music, weather. 🎭

---

## 📶 LoRa + 🚦 Traffic Device

- 🚲 **Bike:** listens on the E32 (GPIO 7/8), prints `looking for Traffic device` every 5 s, answers every message
- 🚦 **Traffic device:** small **D1 Mini ESP32** + E32 — code in `src/traffic_device.cpp` (env `traffic_device`). Sends `TRAFFIC hello N` every 3 s
- ⚠️ **The PC can't talk to the D1 Mini yet:** it shows as **"CP2102 USB to UART Bridge Controller — Error"** → install the **Silicon Labs CP210x** driver, then replug

| E32 pin | D1 Mini pin |
|---|---|
| TXD | **IO16** |
| RXD | **IO17** |
| M0 / M1 | **IO25 / IO26** (or both to GND) |
| VCC / GND | **3.3V** / **GND** |

- ⚠️ Don't put the LoRa on the D1 Mini's **TXD/RXD** pins — those are its USB upload pins
- 📡 **Always attach the antenna before powering a LoRa module**
- [ ] Two-way test: both running → bike shows `Traffic device: TRAFFIC hello 1`, traffic device shows `From bike: BIKE got: …`

---

## 🚗 Radar (HLK-LD2451)

- Built into Finishline on **GPIO 21 / 1**, looks up to **150 m** back. Plays **di-di-DAAAH** until it's gone (shorter pause when closer)
  - 🛑 **Bike still:** beeps for **anything moving** behind it (people, cars)
  - 🚴 **Bike moving:** beeps only for things **coming closer** — parked cars / poles stay quiet
  - 🔙 **Backing up:** beeps as you back toward something (backing-up sensor)
  - 🚨 **Backing up within 2 m:** switches to **BEEEEEEP beep beep** (too close!)
  - 🔧 If riding past parked cars still beeps, change `RADAR_APPROACH_FLAG` to `0`
- 🔌 Prints `Radar: NO DATA` if the radar isn't sending — check power + TX/RX wires
- 🧠 It **can't tell a person from a car** — it only sees distance, speed, and direction
- 🙈 It **can't see** a car that's **stopped behind you** or matching your speed (it only sees movement)
- ❓ The target data layout comes from community libraries — **check the numbers make sense on the first real-car test**
- [ ] Real-car test: walk/ride/drive toward the back of the bike → listen for beep-beep-beep, watch the app's map

---

## 🛰️ GPS (built into the Waveshare)

- The SIM7670G modem has **GPS built in** — **no SIM card needed** for position, speed, time
- ✅ The board came with a **GNSS ceramic antenna** → snap it on the **GNSS** connector, **ceramic side up**, inside the **plastic** case (metal blocks GPS)
- ❌ **Not coded yet.** Ideas: crash alert with location (over LoRa without a SIM), speedometer, trip stats, smarter radar, night mode

---

## 📍 Pin Map — Waveshare (the bike)

| 🎀 Part | Signal | GPIO |
|---|---|---|
| 🔘 Buttons | left / right | **41 / 2** (swapped in code so each controls its own side) |
| | shared ground | **40** |
| 💡 Front | left ring / right ring | **3 / 42** |
| 🌙 Rear left | two rings | **4, 5** |
| 🌙 Rear right | two rings chained (14 LEDs) / one ring | **12 / 6** |
| 🔊 Speaker | switch board trigger | **39** |
| 🚗 Radar | radar TX → / radar RX → | **21 / 1** |
| 📶 LoRa | E32 TXD → / E32 RXD → | **7 / 8** (M0 + M1 → GND) |
| 🧭 IMU | SDA / SCL | **15 / 16** (INT on 46 is wired but not used) |

- 💡 LED rings are wired **straight to 5V/GND** now — the MOSFET boards were removed from the lights (switching them on crashed the board)
- 🔊 The speaker still uses its MOSFET switch board

### 🚫 Don't use these pins

| GPIO | Why |
|---|---|
| 17, 18 | 4G modem + GPS (we'll need these for GPS) |
| 45 | boot pin — caused **reset loops** when the LED boards were on it |
| 38 | onboard RGB LED |
| 43, 44 | USB-serial (uploading!) |
| 0 | BOOT button |
| 19, 20 | USB to the modem |
| 47, 48 | not on our header |

### ⚠️ Heads up

- 📷 **Camera:** it needs GPIO 7–16 + 39/41/42/46 → **7 of those are taken**. Best plan: a **separate camera board** (ESP32-CAM / XIAO ESP32-S3 Sense)
- 💾 **SD card:** uses GPIO 4/5/6 → don't use it (those are rear lights)

---

## ⚡ Power Rules (please don't skip 🙏)

1. 🔧 **Set the 5V converter to 5.0V** with a multimeter **before** plugging anything in
2. ☝️ **One 5V source at a time** — unplug USB when on battery, or turn the battery off when uploading
3. 🔗 **Every GND joined together**
4. 🔌 Power switch goes on the **5V (red) wire** — **never** on ground
5. 🔋 "5V 2A" is the battery's **speed**, not its size — check its **mAh** for how long it lasts (10,000 mAh ≈ 10–15 h riding)
6. 🛑 The bright brake light is the biggest power user (~1 A when stopped)

---

## 🛠️ How to Upload

Pick the env in PlatformIO's bottom bar → **Upload (→)**. Close the **Arduino IDE**, **Serial Monitor**, and the **app's USB connection** first (they hog the port!).

| 🧪 Program | Env | Board / Port |
|---|---|---|
| **The bike** ✨ | `Finishline` (default) | Waveshare / **COM9** |
| Traffic device | `traffic_device` | D1 Mini / (after the driver) |
| Is the board alive? | `hello_waveshare` | Waveshare |
| IMU | `imu_test` | Waveshare |
| Radar | `radar_test` | Waveshare |
| All LEDs on | `all_lights_on` | Waveshare |
| Rear red only | `rear_red` | Waveshare |

> 🪄 COM numbers can change when you switch USB ports — check **Device Manager** if an upload fails.

---

## ✅ To-Do (biggest first)

- [ ] 📱 Get **VeloBike** showing up in **Bluefy**
- [ ] 🚦 Install the **CP210x driver**, upload `traffic_device`, do the **two-way LoRa test**
- [ ] 🚗 **Real-car radar test**
- [ ] 🚴 **Ride test**: tune `BRAKE_G` (0.12), `STILL_G` (0.02), crash angle (45°) on real rides
- [ ] 🛰️ Code the **GPS**
- [ ] 🔊 Add a **10 kΩ resistor** from the speaker board's TRIG to GND (stops clicks during resets)
- [ ] 🔦 Replace the **burnt-out ring on GPIO 6** if not done yet
- [ ] 🧭 If the IMU is on **5V**: check SDA/SCL read **~3.3V**
- [ ] 💬 Tell **jdriver0406**: the app now uses Bluetooth + a real map, and `main.cpp` is the **old** wiring — **Finishline** is the program that matches the bike

## 🛍️ Shopping List

- [ ] 📡 SMA male → SMA female **bulkhead** cable, ~5 ft, **not RP-SMA** (LoRa antenna out of a metal box)
- [ ] 📷 Separate camera board (ESP32-CAM / XIAO ESP32-S3 Sense) — if you still want a camera
- [ ] 📏 USB power meter (to measure real battery use)

---

<div align="center">

### 💕 Look how far it's come, Katty! One tiny step at a time. 💕

🌸 *Update this file whenever something changes* 🌸

</div>
