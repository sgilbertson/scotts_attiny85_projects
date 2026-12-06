# Optical flash trigger with "S2" mode

## Concept

Many cameras emit a "pre-flash", before the shutter opens, then the "real" flash during the exposure. A dumb optical trigger fires the external flash on the first pulse, and the second pulse normally has no effect (either because it's rejected by the external flash or because the capacitors in the external flash need time to recharge).

Many speedlights have an "S2" mode, which allows the external flash to be fired on the second pulse. This is useful for triggering a flash that is not synchronized with the camera's shutter, such as a strobe light.

This project uses an ATTiny85 with a phototransistor to trigger a flash on the second pulse of the external flash.

## Uploading

The PlatformIO upload uses AVRDUDE with the longer erase delay required by the
Trinket bootloader. Press and release Reset, wait for the red LED to pulse, then
start the upload before the bootloader times out. Uploading erases the previous
sketch before writing and verifying the new one.

## Wiring

The phototransistor is connected to the ATTiny85's comparator through a capacitor. A flash produces a positive-going pulse at the comparator input; the comparator interrupts when that input rises above its internal 1.1 V reference.

```
   9V BATTERY
   (+) ──[ Power Switch ]──> Trinket BAT+
   (-) ────────────────────> Trinket GND

   OPTICAL SENSOR (AC-COUPLED TO PIN #1 / AIN1)
   Trinket 5V ── Collector of PT928-6C-F
       Emitter ──┬──|| C1: 10nF ──[ R4: 10kΩ ]──┬──> Trinket Pin #1
                 │                              │    (PB1 / AIN1)
                 │                              │
             [ R1: 10kΩ ]                   [ R2: 100kΩ ]
                 │                              │
   Trinket GND ──┴──────────────────────────────┘

   From the Pin #1 / R2 junction:
     D1 (BAT54): cathode to junction, anode to Trinket GND
     D2 (BAT54): anode to junction, cathode to Trinket 5V

   OPTOCOUPLER OUTPUT (4N35 / PC817)
   Trinket Pin #2 ──[ R3: 330Ω ]──> Opto Pin 1 (Anode)
   Trinket GND ───────────────────> Opto Pin 2 (Cathode)

   Cactus V5 Center Pin / Tip ────> Opto Pin 5 (4N35) / Pin 4 (PC817) [Collector]
   Cactus V5 Ground / Sleeve  ────> Opto Pin 4 (4N35) / Pin 3 (PC817) [Emitter]
```

The breadboard prototype uses a PT928-6C-F phototransistor. With the lens facing you and the leads pointing down, the right lead (pin 1) is the collector, and the left lead (pin 2) is the emitter.

R1 converts the phototransistor current into a positive-going voltage. C1 and R2 AC-couple that voltage, while R4 limits transient current and D1/D2 clamp excursions near the supply rails. These values are starting points, not verified component selections. Measure the input waveform, including negative transients and the effect of the onboard pin 1 LED, before relying on the circuit.

## Signals and waveforms

I did a test using a Sony DSC-HX80 camera, aiming its flash away from the phototransistor, so that it would illuminate a wall and the phototransistor would see only reflected light.

In this oscilloscope trace, CH1 is "Pin #1" (the input signal from the phototransistor, through the capacirot) and CH2 is "Pin #2" (the output signal to the optocoupler).

![scope_bothPulses.jpg](scope_bothPulses.jpg)

The portion of each pulse above the 1.1 volt threshold was approximately 50 microseconds.

![scope_onePulse.jpg](scope_onePulse.jpg)

## A note on spectral sensitivity

Visible light wavelengths range from approximately 400 nm to 700 nm. The PT928-6C phototransistor is intended to respond to infrared, and it is most sensitive to wavelengths near 925 nm (infrared). However, it does not have a filter on it, so its spectral sensitivity graph includes the entire visible range, albeit with lower sensitivity.

Also, the output of a Xenon flash (like the one on a camera, which is used to trigger our circuit) is not entirely within the visible range. It has significant peaks in the infrared range.

It may be possible to add a filter that blocks wavelegths beyond 700 or so, but without such a filter an infrared remote control can be expected to trigger the circuit. For the most part that shouldn't be a problem because (a) really, are you messing with an infrared remote during a photography session, and (b) the remote will have no effect unless its specific emitted code roughly corresponds to the timing of a pre-flash followed by a main flash.
