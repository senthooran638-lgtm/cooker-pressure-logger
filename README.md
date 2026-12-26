# Cooker Pressure Logger (ESP32-S3)

Monitors steam cooker pressure, times the pressure hold and sends JSON over MQTT.

- Alarm above 2.05 bar (continuous buzzer and LED)
- Hold timer counts between 1.9 and 2.05 bar; intermittent buzzer when complete
- Readings are saved on the board when the connection is down

## Wiring (Wokwi)
| Part | ESP32-S3 |
|---|---|
| Potentiometer VCC / GND / SIG | 3V3 / GND / GPIO4 |
| Buzzer | GPIO5 and GND |
| LED with 220 ohm resistor | GPIO6 and GND |

## Serial commands
`f` net cut, `n` net on, `r` new batch

## Status
Simulation only. A potentiometer stands in for the 4-20 mA pressure transmitter.
Hold time and lower limit are demo values. Not tested on real hardware.
This is not a safety device; the vessel needs its own mechanical safety valve.
