# ByteBuddy V1 – Interactive ESP32 Desktop Companion

A USB-powered **ESP32** desktop companion with a **128×64 I2C OLED** display and **two TTP223 capacitive touch sensors**. ByteBuddy features expressive animated eyes, a dedicated 18-emoji Pet Mode, a non-blocking Pomodoro study timer, three touch-friendly mini-games, and customizable settings—all built in clean, modular Arduino C++.

---

## Features

* **Animated Eyes & Personality (`Expressions.h`):**
  * **4 Independent Eye Styles:** `Square`, `Round`, `Narrow`, `Wide`
  * **6 Sculpted Expressions + Mixed Mode:** `Normal`, `Happy`, `Sad`, `Angry`, `Focus`, `Sleepy`, and `Mixed` (random mood cycling)—all sculpted directly from the eye silhouette without inner pupils or floating eyebrows.
  * **Smooth ~40 FPS Motion:** Startup wake-up sequence, natural random blinking, randomized idle glances, sleep breathing, and multi-tap reactions (Look Left/Right, Happy bounce, Angry shake, Sad crying tears).
* **Pet Mode (`PetMode.h`):**
  * **18 Animated Emoji Reactions** tailored for two touch sensors:
    * **Left Pad (9 Cute / Love):** `Cute Smile`, `Innocent`, `Heart Eyes`, `Kiss Heart`, `Blush`, `Wink`, `Starry`, `Vibing`, `Cozy`
    * **Right Pad (9 Tease / Drama):** `Surprised!`, `Side Eye`, `Nervous`, `Grumpy`, `Furious!`, `Sad Pout`, `Crying`, `Dizzy`, `Sleepy`
    * **Long Touch (Either Pad):** Triggers `Kiss Heart`
* **Pomodoro Study Timer (`Pomodoro.h`):**
  * Non-blocking `millis()` countdown (default **25 min Study / 5 min Break**, adjustable in Settings).
  * `Start`, `Pause`, `Resume`, `Reset`, and `Mode` (`Study ↔ Break`).
  * Live mini **Focus** eyes during Study, **Happy** eyes during Break, and a 4.5 s sparkle celebration on completion.
* **Three Mini-Games (`Games.h`):**
  * **Paddle Ball:** Angle-based ball bounce physics and gentle speed ramp.
  * **Dino Runner:** Animated running Dino, 3 cactus variants, and varied obstacle pacing.
  * **Catch Game:** Slide a basket to catch coins (`+1`) and dodge `X` bombs (`-1` life) with 3 lives.
  * Tracks separate session high scores (`Best`) for each game.
* **Settings Menu (`DeskBuddy.ino`):**
  * `Eye Style`, `Expression` (with live preview), `Brightness` (`20%–100%`), `Anim Speed` (`Slow / Normal / Fast`), `Study Min` (`5–60m`), `Break Min` (`1–20m`), `Sleep Now`, and `< Back`.

---

## Hardware & Bill of Materials

| Component | Quantity | Notes |
| :--- | :---: | :--- |
| ESP32 Development Board (30-pin) | 1 | USB-powered (5 V USB → onboard 3.3 V regulator) |
| 128×64 I2C OLED Display (SSD1306) | 1 | Auto-detected at `0x3C` or `0x3D` (400 kHz I2C) |
| TTP223 Capacitive Touch Sensor | 2 | Momentary, Active-High |
| Breadboard & Jumper Wires | 1 set | No external resistors, IMU, buzzer, or battery needed |
| USB Cable | 1 | Power and programming (`115200` baud Serial) |

---

## Circuit Connections & Pinout

| Component | Module Pin | ESP32 Pin | Purpose |
| :--- | :--- | :--- | :--- |
| 128×64 I2C OLED | `VCC` | `3V3` | 3.3 V power |
| 128×64 I2C OLED | `GND` | `GND` | Common ground |
| 128×64 I2C OLED | `SDA` | `GPIO 21` | Hardware I2C Data (`I2C_SDA_PIN`) |
| 128×64 I2C OLED | `SCL` | `GPIO 22` | Hardware I2C Clock (`I2C_SCL_PIN`) |
| Left TTP223 Sensor | `VCC` / `GND` / `SIG` | `3V3` / `GND` / `GPIO 18` | Left touch input (`TOUCH_LEFT_PIN`) |
| Right TTP223 Sensor | `VCC` / `GND` / `SIG` | `3V3` / `GND` / `GPIO 19` | Right touch input (`TOUCH_RIGHT_PIN`) |

> **Pin Safety Note:** GPIO `18`, `19`, `21`, and `22` avoid ESP32 boot-strapping pins (`0, 2, 5, 12, 15`), USB UART pins (`1, 3`), SPI flash pins (`6–11`), and input-only pins (`34–39`).

```text
                    +-----------------------+
                    |      ESP32 (30-Pin)   |
                    |                       |
   +--------+       |   3V3           GND   |       +-------------+
   | OLED   |-------+---VCC           GND---+-------| Left TTP223 |
   | 128x64 |  SDA--+---GPIO 21   GPIO 18---+--SIG  | (Active HI) |
   | (I2C)  |  SCL--+---GPIO 22             |       +-------------+
   +--------+       |             GPIO 19---+--SIG  +-------------+
                    |   GND           3V3   |-------| Right TTP223|
                    |    |             |    |  GND  | (Active HI) |
                    +----+-------------+----+-------+-------------+
                         |   USB Power |
                         +-------------+
```

---

## System Diagrams

### 1. Hardware & Software Architecture

![System Architecture](images/system_architecture.png)

### 2. Main Application State Machine

![Main Application State Machine](images/state_machine.png)

### 3. Touch Detection Logic (`TouchControl.h`)

![Touch Detection Flowchart](images/touch_detection_flowchart.png)

### 4. Complete Firmware Master Flowchart (`40 FPS`)

![Master Flowchart](images/master_flowchart.png)

### 5. Pomodoro Timer Flow (`Pomodoro.h`)

![Pomodoro Timer Flowchart](images/pomodoro_flowchart.png)

---

## Arduino IDE Setup & Libraries

Install these libraries via **Sketch → Include Library → Manage Libraries**:
1. **Adafruit SSD1306**
2. **Adafruit GFX Library**
3. **Adafruit BusIO** *(installed automatically as a dependency)*

**Board Setup:**
1. Select your **ESP32 Dev Module** board and COM port in **Tools → Board / Port**.
2. Open `ByteBuddy/ByteBuddy.ino` in Arduino IDE (all `.h` files open as tabs automatically).
3. Keep hands away from both TTP223 pads during power-up/reset so the sensors calibrate their baseline cleanly.
4. Click **Upload** (Serial Monitor: `115200` baud).

---

## Project File Structure

```text
ByteBuddy/
├── ByteBuddy.ino      # Top-level AppState machine, Main Menu, Settings UI & 40 FPS loop
├── Display.h          # I2C OLED auto-detect (0x3C/0x3D), contrast control & overlay bar
├── TouchControl.h     # Mode-aware debounce (40ms/70ms), short/long press & 3s dual-hold
├── Expressions.h      # 4 Eye Styles x 6 Expressions + Mixed mode, blinking & animations
├── PetMode.h          # 18 animated emoji reactions split across Left/Right touch pads
├── Pomodoro.h         # Non-blocking Study/Break timer, mini eyes & celebration animation
├── Games.h            # Paddle Ball, Dino Runner & Catch Game with session high scores
├── README.md          # Project documentation, wiring, flowcharts & engineering log
└── images/            # Exported Mermaid architecture & flowchart diagrams
```

---

## Touch Controls Guide

### Global Shortcut
* **Hold BOTH sensors (`~3 s`):** Open / Return to **Main Menu** from any screen (with bottom progress bar after `0.35 s`).

### Idle Eyes (`Eyes (Home)`)
* **1 Short Tap (Left / Right):** Eyes look Left or Right and blink.
* **2 Rapid Taps (`< 900 ms`):** Happy petting bounce.
* **3 Rapid Taps:** Angry reaction with horizontal shake.
* **4+ Rapid Taps:** Sad & crying reaction with falling tears.
* **Long Touch (`~0.65 s`, Left or Right):** Gentle petting → Happy bounce.

### Pet Mode (18 Emoji Reactions)
* **Left Short Tap:** Cycle 9 cute reactions (`Cute Smile → Innocent → Heart Eyes → Kiss Heart → Blush → Wink → Starry → Vibing → Cozy`).
* **Right Short Tap:** Cycle 9 dramatic/playful reactions (`Surprised! → Side Eye → Nervous → Grumpy → Furious! → Sad Pout → Crying → Dizzy → Sleepy`).
* **Long Touch (`~0.65 s`, Left or Right):** Triggers **Kiss Heart**.

### Main Menu & Settings
* **Left Short Tap:** Move Up / Decrease value.
* **Right Short Tap:** Move Down / Increase value.
* **Long Touch (`~0.65 s`, Left or Right):** Select / Enter Edit / Confirm.

### Pomodoro Timer
* **Left / Right Short Tap:** Move across `[Start/Pause/Resume]`, `[Reset]`, `[Mode]`.
* **Long Touch (`~0.65 s`, Left or Right):** Activate highlighted button (or dismiss celebration early).

### Mini-Games
* **Paddle Ball & Catch Game:** Hold Left = Move Left, Hold Right = Move Right.
* **Dino Runner:** Tap Left or Right = Jump.
* **Game Over (any game):** Long Touch (`~0.65 s`, Left or Right) = Retry.

---

## Key Engineering Notes

* **Mode-Aware Capacitive Debounce:** TTP223 sensors can trigger prematurely on light hover brushes if debounce is too short, while high debounce causes lag in games. `TouchControl.h` switches automatically between **`40 ms`** press debounce in UI/Menus and **`70 ms`** in Mini-Games (`30 ms` release).
* **Release Lockout (`waitBothRelease`):** When releasing both fingers after the 3-second Main Menu hold, one finger always lifts slightly earlier; `waitBothRelease` prevents that from firing a stray short tap.
* **Non-Blocking Timing:** All animations (~40 FPS), timers (`Pomodoro.h`), and games (`Games.h`) run on `millis()` so touch input is polled thousands of times per second without `delay()` stalls.
* **Input-Driven Game Design:** All three included games were tuned on physical TTP223 hardware for responsive 2-pad playability.

---

## Engineering Log: Diagnostics, Challenges & Test Results

### 1. Diagnostic Tests Performed

| Stage | Diagnostic / Test | What Was Verified | Outcome |
| :---: | :--- | :--- | :---: |
| **1 & 5** | `HardwareCheck` Sketch | Scanned I2C bus (`0x3C`/`0x3D`), rendered full-screen OLED border + X + circle test pattern, measured 2-second idle baseline on both TTP223 sensors to confirm Active-High momentary output, and finalized touch pins to `GPIO 18` & `GPIO 19`. | **Passed** |
| **2–4** | Basic Eyes → 4×6 Styles → 40 FPS Animation | Verified symmetric rounded-square eyes, all 24 style × expression combinations using black masking (no pupils/eyebrows), wake-up sequence, random blinking, idle glances, and sleep breathing. | **Passed** |
| **6** | Touch Detection Engine | Verified `PRESSED`/`RELEASED` edges, short taps, `650 ms` `TOUCH_SELECT` on either pad, anti-repeat locking, and dual-hold menu countdown bar with `waitBothRelease` anti-ghosting. | **Passed** |
| **7** | Main Menu & Navigation | Verified scrolling 4-row menu, `Eyes (Home)`, `Sleep`, and returning via dual hold. | **Passed** |
| **8** | Pomodoro Study Timer | Verified non-blocking `millis()` countdown, Start/Pause/Resume/Reset/Mode switching, mini `Focus`/`Happy` eyes, and completion celebration. | **Passed** |
| **9A–9D** | Standalone Mini-Game Tests | Built and tested **Paddle Ball**, **Dino Runner**, **Space Shooter**, and **Catch Game** individually before integrating `Games.h`. | **3 Passed, 1 Excluded** |
| **10–11** | Settings, Mixed Mode & Pet Mode | Verified live eye preview, contrast brightness (`20%–100%`), animation speeds, Pomodoro duration syncing, `Mixed` random moods, multi-tap idle reactions, and 18-emoji Pet Mode. | **Passed** |

---

### 2. Problems Faced, Difficulties & Solutions

1. **TTP223 Hover Sensitivity vs. Input Latency (Biggest Hardware Difficulty):**
   * *Problem:* At `25–35 ms` debounce, the capacitive TTP223 sensors sometimes fired before solid finger contact due to air-gap/hover sensitivity. Raising press debounce to `150 ms` eliminated false triggers, **but** introduced noticeable lag (`150–175 ms`) in mini-games and dropped quick taps; additionally, a `5000 ms` dual-hold menu shortcut felt too slow.
   * *Solution:* Implemented **mode-aware asymmetric debouncing** (`40 ms` press in UI/Menus, `70 ms` press in Mini-Games, `30 ms` release) and shortened the dual-hold Main Menu trigger to **`3000 ms` (`3 s`)**.

2. **Space Shooter Unsuitable for Two Capacitive Touch Pads:**
   * *Problem:* Although `Stage 9C` (Space Shooter with auto-fire and 3 lives) compiled and ran cleanly, testing on physical hardware showed that aiming and dodging simultaneously with only two binary touch pads felt awkward compared to paddle/jump games.
   * *Solution:* Excluded Space Shooter from V1 and kept the three games that play naturally on Left/Right touch pads (**Paddle Ball**, **Dino Runner**, **Catch Game**).

3. **Paddle Ball Initial Speed Too Fast (`84 px/s`):**
   * *Problem:* At 40 FPS, `ballVY = -2.1` crossed the 53-pixel arena height in ~0.6 seconds, making rallies too frantic.
   * *Solution:* Slowed down and then fine-tuned `+10%` (`ballVY = -1.27`, `ballVX = ±1.10`, `PADDLE_SPEED = 3.1`) for comfortable play.

4. **Dino Runner Obstacle Rhythm Too Predictable:**
   * *Problem:* With `MAX_OBSTACLES = 2` and a narrow random gap, cacti arrived at a nearly constant beat.
   * *Solution:* Expanded to `MAX_OBSTACLES = 4` with 3 cactus variants (`small`, `tall`, `double`) and 3 pacing bands (tight burst, normal gap, calm 2+ s stretch) clamped to Dino’s air time (`obsSpeed * 38`) so all spawns stay clearable.

5. **Single Long-Press Opening Main Menu Unexpectedly:**
   * *Problem:* Initially, long-pressing one sensor on `APP_EYES_IDLE` opened the Main Menu directly instead of reserving menu entry for the dual-sensor hold.
   * *Solution:* Updated `handleTouchInEyesIdle()` so single-sensor long touch triggers a playful Happy petting bounce, leaving the `3 s` dual-sensor hold as the dedicated Main Menu trigger from Idle Eyes.

6. **Pet Mode Emoji Realism & Eye-Closing Transitions:**
   * *Problem:* First version of `PetMode.h` snapped between reactions, used text `'3'` for Kiss Heart, and drew flat lines for closed eyes.
   * *Solution:* Added `smoothApproach()` interpolation, continuous `sinf()` animations, curved `drawCurvedEyelid()` arcs (`⌒` / `◡`), symmetric pixel hearts (`15×13` & `9×8`), and a dedicated Kiss Heart (`😘`) animation.

7. **Safety Evaluation of Parallel Mechanical Push Buttons:**
   * *Difficulty:* Considered wiring 4-pin tactile buttons directly onto `GPIO 18` & `19` alongside the TTP223 sensors.
   * *Decision:* Avoided parallel wiring on the same pins because TTP223 `SIG` is an active push-pull output—pressing a mechanical switch tied to `3V3` or `GND` while TTP223 drives the opposite level would short `3.3 V` to `GND`. Kept clean TTP223-only wiring on `GPIO 18` & `19`.

8. **Static Eye Motion & Code Hygiene Fixes:**
   * Added ~40 FPS `millis()` eased animation after Stage 3 static testing, and caught/removed a duplicate `loop()` definition during incremental firmware integration.
