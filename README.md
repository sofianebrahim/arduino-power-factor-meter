# Arduino Power Factor Meter

Measures RMS voltage, RMS current, real power, apparent power and power factor of an AC load.

## Hardware
- Arduino board
- 220V to 12V transformer + voltage divider (96.2k / 9.7k) on `A0`
- Current sensor on `A1`, AC-coupled through a capacitor and re-biased

## How it works
1. On startup, 1000 readings are averaged to find each channel's offset.
2. Every 400 samples:
   - Vrms, Irms = root of the mean of squares
   - P = mean of v × i
   - S = Vrms × Irms
   - PF = P / S
3. Circular buffers (64 samples) compensate for phase shift (`phaseDelaySamples = -8`).

## Usage
Upload `Power_Factor_Calculation.ino` and use 115200 baud.
- `plotting = true`: live waveforms on the Serial Plotter (current in mA)
- `plotting = false`: numeric results on the Serial Monitor

## Calibration
**These values are specific to our hardware. Adjust them in the code before trusting any reading.**

| Constant | Current value | How to set it |
|---|---|---|
| `V_REF` | 4.5 | Measure the Arduino ADC reference voltage (usually the 5V pin) |
| `R_TOP`, `R_BOTTOM` | 96.2, 9.7 | Measured values of your divider resistors (kΩ) |
| `TRANSFORMER_RATIO` | 235.0 / 13.4 | Measured input / output voltage of your transformer |
| `VOLTAGE_CALIBRATION_FACTOR` | 0.918 | New = old × (multimeter Vrms / Arduino Vrms) |
| `ampsPerVolt` | 1.601110363 | New = old × (multimeter Irms / Arduino Irms) |
| `phaseDelaySamples` | -8 | Tune with a resistive load until PF is close to 1 |

The sampling rate differs between plotting and printing modes, so tune the phase delay in the mode you measure with.

## Safety
This project involves mains voltage (220V). Keep all mains connections insulated and never touch the circuit while it is powered.
