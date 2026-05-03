<div align="center">

# SonarBelt 🦯

### *An assistive obstacle-detection belt for visually impaired users.*

<br>

<p>
  <img src="https://img.shields.io/badge/Built_in-Class_6-22c55e?style=for-the-badge&labelColor=000" />
  <img src="https://img.shields.io/badge/Arduino-00979D?style=for-the-badge&logo=arduino&logoColor=white&labelColor=000" />
  <img src="https://img.shields.io/badge/C++-00599C?style=for-the-badge&logo=cplusplus&logoColor=white&labelColor=000" />
  <img src="https://img.shields.io/badge/license-MIT-93c5fd?style=for-the-badge&labelColor=000" />
</p>

<br>

</div>

## What this is

A small wearable obstacle detector. An ultrasonic sensor mounted at waist height continuously measures distance to whatever is in front of the wearer. A piezo buzzer beeps with rising pitch and rising frequency as objects get closer, giving the wearer an intuitive "audio depth" of what's ahead.

The closer something gets, the faster and higher-pitched the beeping. Past one meter, silent. Inside three centimeters, screaming. In between, a smooth interpolation that your ears learn to read after a few minutes of wearing it.

Built in **Class 6** as a school project. Rebuilt and cleaned up four years later because the original code was lost and the idea is still good.

## Why a belt and not a cane

The traditional white cane works by sweeping. You poke at the floor in front of you and feel what's there. That works at floor level. It misses things at chest height. It misses overhanging branches, half-open doors, low-hanging signs, parked car side-mirrors.

A waist-mounted ultrasonic sensor sees forward in a cone, so it catches obstacles a cane misses. The audio feedback is hands-free, which means the wearer can keep using their cane *and* this together. They complement each other instead of replacing each other.

This isn't a replacement for a cane. It's an extra layer.

## How it works

```
                 ┌─────────────┐
                 │   HC-SR04   │
                 │  ultrasonic │
                 │    sensor   │
                 └──────┬──────┘
                        │ 40kHz pulse out
                        │ echo return time in
                        ▼
              ┌────────────────────┐
              │   Arduino Uno      │
              │                    │
              │  1. Send trigger   │
              │  2. Time the echo  │
              │  3. Smooth (3-tap) │
              │  4. Map to tone    │
              │  5. Drive buzzer   │
              └─────────┬──────────┘
                        │
                        ▼
                 ┌─────────────┐
                 │ Piezo buzzer│
                 │ tone(Hz) +  │
                 │ interval(ms)│
                 └─────────────┘
```

### The HC-SR04 ultrasonic sensor

The sensor sends a 40kHz ultrasonic pulse and listens for the echo. The time between pulse and echo, divided by twice the speed of sound, is the distance.

In code:

```cpp
distance_cm = pulse_duration_microseconds / 58
```

The `58` comes from `(speed of sound in cm/μs) × 2`, because the pulse travels there *and* back.

### Two things change with distance

| Distance | Tone (Hz) | Beep interval (ms) | Beeps per second |
|----------|-----------|---------------------|---------------------|
| 100 cm | 400 | 600 | ~1.6 |
| 50 cm | 1200 | 340 | ~3 |
| 10 cm | 1860 | 130 | ~7.5 |
| 3 cm | 2000 | 80 | ~12 |

Both tone *and* interval change linearly with distance. This double-encoding matters because either one alone is ambiguous. Tone-only would mean a buzzing alarm at close range; interval-only would mean less information per beep. Combining them makes it easy for the wearer to distinguish "wall at chest height" from "person walking towards me."

### Smoothing the readings

HC-SR04 readings can spike. A wall that's actually 80cm away sometimes reads as 5cm for a single sample. Without smoothing, the buzzer would scream every few seconds at nothing.

A 3-sample moving average kills 90% of these spikes without adding noticeable lag:

```cpp
int getSmoothedDistance() {
  distanceBuffer[bufferIndex] = readDistanceCm();
  bufferIndex = (bufferIndex + 1) % 3;
  long sum = 0;
  for (int i = 0; i < 3; i++) sum += distanceBuffer[i];
  return sum / 3;
}
```

A real version would use a median filter instead of a mean (single spikes get rejected entirely instead of just diluted), but at Class 6 this was fine.

## Hardware

| Component | Role | Cost |
|-----------|------|------|
| Arduino Uno | Microcontroller | ₹400 |
| HC-SR04 ultrasonic sensor | Distance measurement | ₹70 |
| Piezo buzzer (active type) | Audio output | ₹15 |
| 9V battery + barrel jack adapter | Portable power | ₹40 |
| Belt clip / velcro strap | Mounting | ₹50 |
| Wires + small breadboard | Connections | ₹100 |

**Total: ~₹675.**

### Wiring

![Wiring diagram](wiring.svg)

```
HC-SR04 VCC    → Arduino 5V
HC-SR04 GND    → Arduino GND
HC-SR04 TRIG   → Arduino D9
HC-SR04 ECHO   → Arduino D10

Buzzer (+)     → Arduino D8
Buzzer (-)     → Arduino GND

Battery        → Arduino barrel jack (regulated to 5V on board)
```

## Running it

1. Open `sonar_belt.ino` in the Arduino IDE
2. Select Board: Arduino Uno, Port: whatever your USB shows
3. Upload
4. Open Serial Monitor at 9600 baud to see live distance readings (optional, for debugging)
5. Disconnect from laptop, plug in 9V battery, you're portable

## What I'd do differently now

Two years and several projects later, things I'd change:

- **Median filter instead of mean.** Three-sample mean reduces spikes by 33%; three-sample median rejects single spikes entirely. Better signal for the same compute cost.
- **Vibration motor option.** Audio feedback is fine indoors but cuts through poorly in noisy environments (busy roads, crowded markets). A vibration motor on the belt instead of (or alongside) the buzzer would work in places where audio doesn't.
- **Multiple sensors with directional encoding.** One sensor sees forward in a cone. Three sensors (left/center/right) would let the user know *where* the obstacle is, not just that something is there. Different beep tones per direction.
- **Auto-calibration on startup.** The current code assumes "max" is 100cm. A calibration mode that records the wearer's typical baseline (open room vs corridor) and adjusts thresholds would feel less arbitrary.
- **Lithium battery pack instead of 9V.** A 9V battery dies fast. A small Li-ion pack with USB charging would last 10x longer.

This list only exists because the project actually works. The Class 6 version was what fit in Class 6 time. Doing it again with these improvements would make a meaningful version 2.

## License

MIT. Fork it, improve it, ship a real assistive device built on top of it.

---

<div align="center">
<sub>Built by <a href="https://github.com/RicKanjilal"><b>Ric Kanjilal</b></a> · Class 6 (rebuilt) · Don Bosco School, Liluah · Kolkata</sub>
</div>
