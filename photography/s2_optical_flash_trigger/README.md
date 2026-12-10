# Optical flash trigger with S1 and S2 modes

## Concept

Many cameras emit a "pre-flash", before the shutter opens, then the "real" flash during the exposure. A dumb optical trigger fires the external flash on the first pulse, and the second pulse normally has no effect (either because it's rejected by the external flash or because the capacitors in the external flash need time to recharge).

Many speedlights have an "S2" mode, which allows the external flash to be fired on the second pulse. This is useful for triggering a flash that is not synchronized with the camera's shutter, such as a strobe light.

This project uses an ATtiny85V-10PU and a phototransistor to trigger a flash on
either the first pulse (S1) or the second pulse (S2).

## Mode selection and battery check

The trigger starts in S2 mode whenever power is switched on. Press the button
once to show the current mode: one LED flash means S1, two mean S2. Press it
again within three seconds to change modes and show the new mode; subsequent
presses within three seconds continue to toggle it. After three seconds, the
next press only reports the mode. The indicator is otherwise off. Both S1 and
S2 modes have been tested on the ATtiny85V.

The firmware estimates supply voltage periodically using the chip's nominal
1.1 V bandgap. Below approximately 2.0 V it disables both flash triggering and
the button/indicator; triggering resumes above approximately 2.1 V. The mode
is retained while power remains on. These thresholds are approximate:
bandgap and ADC tolerances, load-related voltage drops, and sampling delay can
make the actual cutoff substantially different. This software check is not a
precision voltage supervisor or a substitute for brown-out protection. The
two-AA circuit and low-voltage cutoff have not been verified on hardware.

The firmware keeps running while waiting for flashes; turning off the indicator
does not put the microcontroller to sleep.

## Uploading

The default PlatformIO environment, `attiny85v`, targets a bare ATtiny85V using
the internal 8 MHz oscillator divided by two. ATTinyCore sets the prescaler at
startup; the firmware is compiled for 4 MHz. Select an ATtiny85V-10PU rather
than assuming a standard ATtiny85 is rated down to 1.8 V.

The chip must first be configured for the internal 8 MHz oscillator with
CKDIV8 enabled (low fuse `0x62`, as in ATTinyCore's **4 MHz internal** option).
Fresh chips normally have this clock setting; verify it if the chip was used
previously. Uploading does not change fuses. Check brown-out detection settings
for the intended battery range; a 2.7 V brown-out threshold may reset the chip
before the batteries reach the chip's lower operating limit. If changes are
needed, use the programmer's fuse configuration instructions and verify the
settings before writing them.

I used a Raspberry Pi Pico running ArduinoISP at 19200 baud to upload code to the chip, based on [https://github.com/grahamwhaley/ArduinoISP-pico](https://github.com/grahamwhaley/ArduinoISP-pico).

Wiring is as follows. At time of writing, there is an error in the original git sources: MISO and MOSI were swapped. The wiring below is what worked for me.

| Pico signal | Pico pin | ATtiny85V DIP pin |
| --- | --- | --- |
| RESET | GP10 | 1 (RESET) |
| MOSI | GP19 | 5 (PB0 / MOSI) |
| MISO | GP16 | 6 (PB1 / MISO) |
| SCK | GP18 | 7 (PB2 / SCK) |
| 3V3 | 36 | 8 (VCC) |
| GND | 3 | 4 (GND) |

With the battery disconnected and the target powered by the Pico's 3.3 V,
select the `attiny85v` environment and upload. If the Pico's serial port is not
selected automatically, specify it with `upload_port` in `platformio.ini` or
run `pio run -e attiny85v -t upload --upload-port /dev/ttyACM0`, substituting
the actual port. Upload performs a chip erase before writing and verifying the
program; EEPROM may also be erased depending on the EESAVE fuse. Disconnect
the Pico before reconnecting the battery, or use appropriate level shifting if
programming a target powered at a different voltage.

An ATtiny85V-10PU was successfully programmed and its flash verified with this
PlatformIO environment and the Pico programmer. Its low fuse read `0x62`;
no fuses were changed during upload.

For the original Trinket prototype, see [trinket5-prototype.md](trinket5-prototype.md).

The firmware's host-side behavior tests can be run from the PlatformIO project
directory with a C++ compiler:

```sh
g++ -std=c++11 -DF_CPU=4000000L -Itest/host test/host/test_firmware.cpp -o /tmp/s2-trigger-test
/tmp/s2-trigger-test
```

These tests simulate the controls and ADC; they do not replace hardware tests.

## Wiring

The phototransistor is connected to the ATtiny85V's comparator through a capacitor. A flash produces a positive-going pulse at the comparator input; the comparator interrupts when that input rises above its internal 1.1 V reference.

```
   TWO AA BATTERIES
   (+) ──[ Power Switch ]──> VCC (DIP pin 8)
   (-) ────────────────────> GND (DIP pin 4)
   100nF capacitor between VCC and GND, close to the chip
   10kΩ resistor between RESET (DIP pin 1) and VCC

   OPTICAL SENSOR (AC-COUPLED TO PB1 / AIN1)
   VCC ── Collector of PT928-6C-F
       Emitter ──┬──|| C1: 10nF ──[ R4: 10kΩ ]──┬──> PB1 / AIN1
                 │                              │    (DIP pin 6)
                 │                              │
             [ R1: 10kΩ ]                   [ R2: 100kΩ ]
                 │                              │
   GND ──────────┴──────────────────────────────┘

   From the PB1 / R2 junction:
     D1 (BAT54): cathode to junction, anode to GND
     D2 (BAT54): anode to junction, cathode to VCC

   MODE CONTROL
   PB3 (DIP pin 2) ──[ momentary normally-open button ]── GND
   PB4 (DIP pin 3) ──[ 1kΩ ]──> indicator LED anode
   GND ───────────────────────> indicator LED cathode
```

The breadboard prototype uses a PT928-6C-F phototransistor. With the lens facing you and the leads pointing down, the right lead (pin 1) is the collector, and the left lead (pin 2) is the emitter.

The button uses the chip's internal pull-up; leave it open when not pressed.
Use a low-forward-voltage indicator LED and check its brightness across the
battery range. Shield the sensor from the indicator so its flashes do not
produce unwanted triggers. The controls have not been verified across the
battery range.

R1 converts the phototransistor current into a positive-going voltage. C1 and R2 AC-couple that voltage, while R4 limits transient current and D1/D2 clamp excursions near the supply rails. These values are starting points; the bare-chip, two-AA circuit has not yet been verified. Measure the input waveform and optocoupler operation at the highest and lowest expected battery voltages, including negative transients and available output current.

## Output circuits

Choose one output circuit. Both use PB2 (DIP pin 7), which goes high for the
trigger pulse. Keep the flash-side circuit isolated from the battery and
microcontroller grounds.

### Low-voltage output: 4N35 or PC817

```
   PB2 (DIP pin 7) ──[ R3: 330Ω ]──> Opto pin 1 (anode)
   GND ────────────────────────────> Opto pin 2 (cathode)

   Cactus V5 center pin / tip ─────> Opto pin 5 (4N35) / pin 4 (PC817), collector
   Cactus V5 ground / sleeve ──────> Opto pin 4 (4N35) / pin 3 (PC817), emitter
```

The flash-side connection is polarized: the collector must be positive
relative to the emitter. The 4N35's collector-emitter absolute maximum is
30 V; allow margin for transients, and check the actual optocoupler's datasheet
and trigger current. This circuit is not suitable for high-voltage vintage
flash triggers. The optocoupler output and two-AA operation remain untested.

### Experimental high-voltage output: AQY210EH PhotoMOS

The following is a proposed alternative for older flashes, including Sunpak
models. It has **not been validated as safe or compatible with any particular
flash**; the limitations below must be resolved before connecting one.

The [KiCad schematic](kicad/S2_Optical_Flash_Trigger/S2_Optical_Flash_Trigger.kicad_sch)
shows this version, including the sensor and mode controls. The PCB has not been
designed or validated.

```
   PB2 (DIP pin 7) ──[ 220Ω ]──> AQY210EH pin 1 (LED anode)
   GND ────────────────────────> AQY210EH pin 2 (LED cathode)

   Flash trigger ──[ 330Ω ]──┬── AQY210EH pin 4
                             │
                       [ P6KE250CA-B ]
                             │
   Flash return ─────────────┴── AQY210EH pin 3
```

The PhotoMOS output and the bidirectional TVS are nonpolarized. The 330 Ω
resistor is in series with the flash trigger; the TVS is directly across the
PhotoMOS output pins, on the relay side of that resistor.

- Panasonic rates the [AQY210EH](https://industry.panasonic.com/ap/en/products/control/relay/photomos/number/aqy210eh)
  for 350 V absolute maximum, but recommends no more than 280 V load voltage.
  The [P6KE250CA](https://www.littelfuse.com/products/overvoltage-protection/tvs-diodes/leaded/p6ke/p6ke250ca)
  has 214 V standoff and a maximum clamp of 344 V at 1.8 A for a 10/1000 µs
  pulse. That leaves only 6 V below the relay's absolute maximum at that
  specified test point, not a robust protection margin. Different surge
  currents, waveforms and wiring inductance can produce higher voltage. The
  TVS is not a continuous-voltage regulator, and its surge-energy rating is
  finite. A proposed 200 V maximum steady trigger voltage is below the TVS
  standoff rating, but is not a verified circuit rating and does not guarantee
  protection against spikes. Validate the actual flash and its transients.
- Panasonic recommends 5–30 mA LED current. With two discharged AAs, 220 Ω
  may not provide even the relay's maximum 3 mA operate-current requirement,
  let alone the recommended 5 mA. At 2.0 V, assuming the specified 1.5 V
  maximum LED forward voltage, the ideal resistor current is only about
  2.3 mA, before PB2's output voltage drop. Validate the drive over the
  battery range or redesign it; this value does not guarantee operation.
- The series resistor limits current but does not guarantee protection.
  Check its working-voltage, pulse-energy and power ratings and verify that
  the flash still triggers with 330 Ω plus the relay's on-resistance. Check
  the relay's load-current and pulse ratings against the actual trigger.
- Vintage flashes can expose hazardous voltages and store charge even after
  power is removed. Do not connect this experimental circuit until the
  trigger voltage, current, polarity and transients are characterized with
  appropriately rated equipment and the whole design has been validated.
  Use suitable insulation, enclosure and spacing; do not touch exposed
  flash-side wiring or connect it to grounded measurement equipment.

## Signals and waveforms

The following measurements are from the original 5 V Trinket prototype, not the two-AA circuit. I used a Sony DSC-HX80 camera, aiming its flash away from the phototransistor, so that it would illuminate a wall and the phototransistor would see only reflected light.

In this oscilloscope trace, CH1 is Trinket pin 1 (PB1, the input signal through the capacitor) and CH2 is Trinket pin 2 (PB2, the output signal to the optocoupler).

![scope_bothPulses.jpg](scope_bothPulses.jpg)

The portion of each pulse above the 1.1 volt threshold was approximately 50 microseconds.

![scope_onePulse.jpg](scope_onePulse.jpg)

## A note on spectral sensitivity

Visible light wavelengths range from approximately 400 nm to 700 nm. The PT928-6C phototransistor is intended to respond to infrared, and it is most sensitive to wavelengths near 925 nm (infrared). However, it does not have a filter on it, so its spectral sensitivity graph includes the entire visible range, albeit with lower sensitivity.

Also, the output of a Xenon flash (like the one on a camera, which is used to trigger our circuit) is not entirely within the visible range. It has significant peaks in the infrared range.

It may be possible to add a filter that blocks wavelegths beyond 700 or so, but without such a filter an infrared remote control can be expected to trigger the circuit. For the most part that shouldn't be a problem because (a) really, are you messing with an infrared remote during a photography session, and (b) the remote will have no effect unless its specific emitted code roughly corresponds to the timing of a pre-flash followed by a main flash.
