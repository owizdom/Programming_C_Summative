# Project 1: Smart Occupancy Monitoring and Access Control System

An Arduino Uno counts the people inside a room with a capacity of 5. One button records an entry and one records an exit. A 16x2 LCD shows the count and the free places. The green LED stays on while there is space and the red LED turns on when the room is full.

Tinkercad circuit: https://www.tinkercad.com/things/5d9aW9toPk2-smart-occupancy-monitoring-and-access-control-system?sharecode=Xon1ERNanjDjK-_I26vzheSzSB7k3LT_5IWmXBHD9Hs

![The circuit running in the Tinkercad simulator](circuit.jpg)

## Files

- [`occupancy_monitor.ino`](occupancy_monitor.ino): the sketch. Paste it into the Tinkercad code editor in Text mode and start the simulation.
- [`circuit.jpg`](circuit.jpg): the circuit running in the Tinkercad simulator, LCD showing `Inside: 0/5` and `Free: 5`.
- [`sample_run/serial_output.txt`](sample_run/serial_output.txt): the Serial Monitor output of a real simulation run.

## Circuit

| Part | Arduino pin | Wire colour |
|---|---|---|
| Entry button (right) | D8, other leg to GND | orange |
| Exit button (left) | D9, other leg to GND | yellow |
| Green LED + 220 ohm resistor | D6 | green |
| Red LED + 220 ohm resistor | D7 | purple |
| LCD 16x2 (I2C) SDA | A4 | blue |
| LCD 16x2 (I2C) SCL | A5 | white |
| LCD VCC, breadboard + rail | 5V | red |
| LCD GND, breadboard - rail | GND | black |

The buttons use `INPUT_PULLUP`, so a button reads LOW when pressed and needs no extra resistor.

## How the code works

- Structures: `struct Occupancy` holds the count, the capacity and the totals. `struct Button` holds the debounce state of one button.
- Pointers: every function that changes the room takes a `struct Occupancy *` and changes it through `->`.
- Dynamic memory: `setup()` allocates the occupancy record with `malloc()` and checks for `NULL`. `releaseOccupancy()` gives it back with `free()`. An Arduino `loop()` never ends, so this is the release path if the program ever stops.
- Non-blocking: `millis()` drives the 50 ms debounce, the LCD refresh every 500 ms and the statistics every 10 seconds. There is no `delay()`.
- Error handling: an entry when the room is full and an exit when it is empty are both rejected, counted and reported on the Serial Monitor.
- Functions: `handleEntry`, `handleExit`, `updateLeds`, `updateLcd`, `printStats`, `buttonPressed`, `initOccupancy`, `initButton`, `setupPins` and `releaseOccupancy`.

## Sample run

Five entries fill the room to 5/5, so the red LED turns on and the LCD shows `FULL - WAIT`. The sixth entry is rejected with `ERROR: entry rejected, facility FULL (5/5)`. Five exits empty the room again, and the sixth exit is rejected with `ERROR: exit rejected, occupancy already 0`.
