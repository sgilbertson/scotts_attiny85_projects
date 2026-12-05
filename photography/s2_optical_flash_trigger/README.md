# Optical flash trigger with "S2" mode

## Concept

Many cameras emit a "pre-flash", before the shutter opens, then the "real" flash during the exposure. A dumb optical trigger fires the external flash on the first pulse, and the second pulse normally has no effect (either because it's rejected by the external flash or because the capacitors in the external flash need time to recharge).

Many speedlights have an "S2" mode, which allows the external flash to be fired on the second pulse. This is useful for triggering a flash that is not synchronized with the camera's shutter, such as a strobe light.

This project uses an ATTiny85 with a photodiode to trigger a flash on the second pulse of the external flash.

## Uploading

The PlatformIO upload uses AVRDUDE with the longer erase delay required by the
Trinket bootloader. Press and release Reset, wait for the red LED to pulse, then
start the upload before the bootloader times out. Uploading erases the previous
sketch before writing and verifying the new one.

# Wiring

The photodiode is connected to the ATTiny85's comparator through a capacitor, so that any sudden change in light level causes a positive or negative spike. A comparator on the ATTiny85 detects the positive spike, firing an interrupt.

```
   9V BATTERY
   (+) ──[ Power Switch ]──> Trinket BAT+
   (-) ────────────────────> Trinket GND

   OPTICAL SENSOR (AC-COUPLED TO PIN #1 / AIN1)
   Trinket 5V ──[ R1: 10kΩ ]──┬── Collector (or Photodiode Cathode)
                              │
                             === C1: 10nF
                              │
                              ├──> Trinket Pin #1 (PB1 / AIN1)
                              │
                          [ R2: 100kΩ ]
                              │
   Trinket GND ───────────────┴── Emitter (or Photodiode Anode)

   OPTOCOUPLER OUTPUT (4N35 / PC817)
   Trinket Pin #2 ──[ R3: 330Ω ]──> Opto Pin 1 (Anode)
   Trinket GND ───────────────────> Opto Pin 2 (Cathode)

   Cactus V5 Center Pin / Tip ────> Opto Pin 5 (4N35) / Pin 4 (PC817) [Collector]
   Cactus V5 Ground / Sleeve  ────> Opto Pin 4 (4N35) / Pin 3 (PC817) [Emitter]
```
