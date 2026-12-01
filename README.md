# Robot power protection and telemetry gateway

32-bit ESP32 firmware samples two ADC channels, ramps a PWM demand, latches voltage/current faults, displays data over I2C and reports status over SPI and UART. Potentiometers are calibrated sensor proxies. A separate averaged LC model demonstrates buck and boost equations; the Wokwi circuit does not switch a power converter.

## Demo

1. Run with voltage pot around 2/3 (24V proxy) and current pot around 1/6 (1A proxy).
2. Send `E` over 115200 baud serial: OFF -> RAMP -> ON, reaching PWM 180 after 2 seconds.
3. Turn current above 2/3 (over 4A): FAULT, PWM zero; lowering it alone does not restart.
4. With voltage between 19 and 29V and current below 3.5A, send `R`. State becomes OFF; the next 100ms tick starts ramping if enable remains requested. Send `D` before reset if you want to remain disabled.
5. Reduce voltage below 18V or raise it above 30V while enabled: latched UNDERVOLT / OVERVOLT.
6. Send `D` for disable. Faults remain latched until safe reset even when disabled.

Trip comparisons are strict: <18V, >30V, >4A. Reset window adds voltage/current hysteresis. These are example demonstration thresholds, not battery-specific limits.

## Pin map / virtual BOM

| Device | ESP32 GPIO |
|---|---|
| Voltage pot SIG, 0..36V proxy | 34 |
| Current pot SIG, 0..6A proxy | 35 |
| PWM demand LED through 330 ohm | 25 |
| LCD SDA / SCL | 21 / 22 |
| 74HC595 STCP / DS / SHCP | 5 / 23 / 18 |
| SPI MISO (not used by 595) | 19 |
| UART0 TX / RX | 1 / 3 (serial monitor) |

ESP32 DevKit v1, I2C LCD, 74HC595, 4 LEDs and 4 x 330 ohm, 2 potentiometers, logic analyzer. Virtual LCD uses 3.3V. A physical 5V PCF8574 backpack requires appropriate bidirectional I2C level translation, pull-up review, and a compatible LCD supply.

## Protocol

RX: ASCII E / D / R (case sensitive), optional CR/LF. Bounded receive work and a 16-byte ring prevent UART traffic from starving the 100ms sampling schedule; a full queue rejects newest and increments rx_drops. RX commands have no CRC/authentication.

TX: hex text representing 8 binary bytes:

`A5 STATE DUTY VOLT_LO VOLT_HI AMP_LO AMP_HI CRC`

Volt/current are unsigned centivolts/centiamps, little endian. CRC-8/SMBUS polynomial 0x07, init 0, no reflection, xorout 0, over first 7 bytes. State OFF=0, RAMP=1, ON=2, FAULT=3. Copy a hex line into:

```sh
python tools/decode.py "A5 ... eight bytes from console ..."
```

The following text line gives fault reason and RX drop count. Output is hex text, not a raw-binary UART wire protocol. Corrupt telemetry is rejected by the decoder. There is no framed/CRC-protected RX or remote control network.

## Design limits

Sampling is scheduled every 100ms and the core reacts on its next call; this is not a hard real-time latency guarantee. Use a hardware comparator/e-fuse for fast overcurrent cutoff. analogRead proxies assume ideal linear 12-bit conversion; real ESP32 ADCs need attenuation configuration, calibration, filtering and sensor error budgets. Maximum PWM is a protection demand, not a regulated converter control loop. No RTOS, WiFi, TLS, CAN, battery charging, physical current sensor or hardware validation is claimed.
