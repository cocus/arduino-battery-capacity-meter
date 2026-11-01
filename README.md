# arduino-battery-capacity-meter

Constant-load discharger for single Li-ion cells. Runs on an Arduino Nano
(ATmega328P), shows the readings on an 8-digit 7-segment LCD driven by a
PCF8576-style driver over I2C, and stops the load when the cell drops below
a set voltage. It keeps track of mWh, mAh and elapsed time.

Build with PlatformIO (`pio run -t upload`), env `nanoatmega328new`.

## Pins

| Pin    | Use                                                            |
|--------|----------------------------------------------------------------|
| D3     | Load PWM (`analogWrite`, Timer2 / OC2B, ~490 Hz)               |
| D8     | Load kill: driven low while off, left as input (hi-Z) while on |
| D4     | Button UP (input pullup, active low)                           |
| D5     | Button DOWN                                                    |
| D6     | Button OK                                                      |
| D7     | Button ESC                                                     |
| A0     | Battery voltage                                                |
| A1     | Shunt voltage (current)                                        |
| A4/A5  | I2C SDA/SCL to the LCD driver, address 0x38                    |
| D0/D1  | Serial, 9600 baud                                              |

Buttons use pin change interrupts (PCINT20..23). Timer2 overflow drives
the ADC sampling, so don't use `tone()` or change Timer2 settings, or the
mAh/mWh numbers will be off.

## ADC

Reference is AVcc, and the code assumes it's exactly 5.000 V. If the Nano
is on USB, measure the 5V pin and expect readings to be off by that ratio.

Each value is the average of 8 conversions. A full cycle (8 on A0 + 8 on
A1) takes 16 Timer2 overflows of 2.04 ms each, so 32.64 ms per sample
(~30.6 Hz). That period is what the energy/charge integration uses.

Voltage, A0 (no divider in the code):

    mV = raw * 5000 / 1024

| Cell     | raw  |
|----------|------|
| 4.20 V   | 860  |
| 3.70 V   | 758  |
| 3.10 V   | 635  |
| >= 5 V   | 1023 (reads 4995, clipped) |

A 4.2 V cell needs AVcc above 4.2 V. If the board is powered from the cell
itself, A0 will always read 4995.

Current, A1:

    mA = raw * 5000 / 2048      (shunt mV / 2)

So 1 count is ~2.44 mA, full scale is 2497 mA, and 1 A shows up as 2.0 V
on A1 (raw ~410). `OFFSET_AMPS` is there for zero offset but currently not
applied.

## Display

8 digits, written as one 20-byte block starting at RAM address 0 of the
driver. Digits 0..7 (left to right) are bytes 5..12, the rest are sent as
zero. Bit layout of each digit byte:

| bit  | 7 | 6 | 5  | 4 | 3 | 2 | 1 | 0 |
|------|---|---|----|---|---|---|---|---|
| seg  | b | c | dp | a | g | d | f | e |

The font table (`seven_gbdfdpeac`) is stored in a different order
(g b d f dp e a c, active low) and remapped in `pcf_update()`.

Characters: `0-9` and `A-Z`. Anything else is blank. Letters that can't be
drawn on 7 segments are approximated: K=H, M=n, Q=0, R=A, S=5, V/W=u,
X=A, Z=2.

The decimal point on the last digit is lit while the load is on.

## Screens

OK moves to the next one:

1. Main: `VVVVAAAA`, mV and mA. The decimal point only shows once a value
   reaches 1000, so 4.12 V at 500 mA reads `4.120 500`.
   ESC starts/stops the load (refuses with `NO BATT` if below the limit).
   UP/DOWN change the PWM value (0..100 out of 255).
2. Volts: `V.VVV   V`
3. Amps: `A.AAA   A`, UP/DOWN change PWM here too
4. Energy: `x.xxxWWH` (Wh, decimal point moves as it grows). ESC resets
   the counters.
5. Charge: `x.xxx  AH`. ESC resets the counters.
6. Cutoff: `V.VVV  VL`, 2.200..4.300 V, default 3.100. ESC restores the
   default.
7. Time: `HHMMSS` since the load was turned on.

When the cell hits the cutoff, the load turns off and the display blinks
the total run time until any button is pressed.

Over serial, `+` `-` space and backspace act as UP, DOWN, OK and ESC.
Every 500 ms it prints `millis, mV, mA`.
