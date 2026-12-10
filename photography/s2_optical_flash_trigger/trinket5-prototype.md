# Information about the original prototype

This project was originally prototyped using an Adafruit Trinket 5, because that's what I had lying around. That board is obsolete now. I have re-targeted the project to work with an 8-pin ATTiny85V chip, but I wanted to preserve information about the Trinket prototype, in case anyone has one of those modules and wants to use it for the project.

## PlatformIO environment

The project retains the `trinket5` environment in
`S2OpticalFlashTrigger/platformio.ini`. Select it explicitly when building or
uploading:

```sh
pio run -e trinket5 -t upload
```

Press and release Reset, wait for the red LED to pulse, then start the upload.
The custom AVRDUDE command erases, writes, and verifies the sketch using
`S2OpticalFlashTrigger/trinket-avrdude.conf` for Adafruit's recommended 900 ms
erase delay.

## Firmware and wiring

The two environments share `src/main.cpp` without a compile switch: PB1 is the
comparator input and PB2 drives the optocoupler on both targets. PB3 is the
mode button input and PB4 drives the indicator LED. On the Trinket these are
pins 1, 2, 3 and 4, respectively. Unlike the bare chip, Trinket pin 1 also
has an onboard LED, which loads the input. The button and indicator are not
tested on the Trinket; pins 3 and 4 also connect to USB, so disconnect the
button and indicator while using the USB bootloader.

The Trinket build retains the original 16 MHz configuration and firmware
behavior. Adafruit notes that enabling 16 MHz may require changing the clock
prescaler in the sketch; verify actual timing on the board before relying on
the delay constants. The standalone 4 MHz environment uses ATTinyCore, which
sets its own prescaler at startup.

For the original prototype, use the Trinket's regulated 5 V and GND instead of
the bare-chip battery connections in the main README. Connect the 9 V battery to
BAT+ and GND. The photos in the main README show measurements from that
prototype; revalidate the circuit and optocoupler when using the bare chip.