# Pulse and Oxygen Spot Check

A small table-top unit for looking at a pulse and a rough blood oxygen number. Press the button, rest a finger in the tunnel, and read the screen. It sends each reading to a [home receiver](https://github.com/boodskap/lora-receiver) or a LoRaWAN gateway, and the receiver can pass it on to [Boodskap](https://boodskap.io), an IoT platform. You can print and build it yourself.

![The spot check unit, with the finger tunnel on the right](docs/images/pulse_monitor.png)

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!CAUTION]
> **This is an uncertified proof of concept, not a medical device.** Do not use it to diagnose, to watch over a patient, or to decide about medicine or oxygen.
>
> - **If somebody feels unwell or is short of breath, get medical help at once, whatever the screen says.** Never wait because a number looks normal, and never change a treatment because of a number. For care at home, buy a certified oximeter and ask a doctor how to use it.
> - **The oxygen number is not calibrated.** It comes from a published example formula, so it can be wrong by an unknown amount. It can look normal when the real value is dangerously low.
> - **It can be more wrong on darker skin**, and with cold fingers, poor circulation, nail polish or movement.
> - We state no accuracy, because nobody has measured it.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.
>
> **This product works with mains power or safety. Have a qualified person check it before use, and don't rely on it as your only protection.**

## What it does

- **A spot check, not a monitor.** It measures only when you press the button. It does not watch anybody, and it raises no alarm by itself.
- **It would rather say nothing.** Four looks in a row have to agree. Otherwise it says "No clear reading".
- **It never says that a reading is good.** Outside limits that you set, it says so. Inside them, it says "Not a medical device".
- **Each reading is sent once.** One that can't be delivered within ten minutes is dropped, so an old number never arrives as a new one. It can also keep readings on the screen only.
- **No charging while a finger is in it.** The battery pack has to come out of the case to be charged, and the unit refuses to measure on USB power.
- **The finger rests freely.** The tunnel has no spring or clip.

There is no solar panel, because it is used indoors for a minute at a time.

## Contents

[How it fits together](#how-it-fits-together) · [Parts and cost](#parts-and-cost) · [Printing](#printing) · [Wiring](#wiring) · [Circuit board](#circuit-board) · [Loading the firmware](#loading-the-firmware) · [Assembly](#assembly) · [Checking the electronics](#checking-the-electronics) · [Using it](#using-it) · [Battery life](#battery-life) · [LoRaWAN](#using-a-lorawan-gateway) · [Limits and cautions](#limits-and-cautions) · [Packaging](#packaging) · [To make this a product](#to-make-this-a-product)

## How it fits together

![Cutaway of the unit on a table, with a finger in the tunnel above the sensor](docs/images/cutaway.png)

![Exploded view of the unit with its parts named](docs/images/exploded.png)

The pictures are drawn from the 3D model. Small details on the bought boards are simplified. The antenna, the magnetic contacts, the screws, the foam tape and the wires are left out.

## Parts and cost

One unit costs about **₹2,520** in parts, plus about ₹250 for the case and assembly materials, before delivery. It needs a [receiver](https://github.com/boodskap/lora-receiver#parts-and-cost) (about ₹3,100) or a LoRaWAN gateway to send to, but it also works alone. Prices were seen in December 2026, and those marked "est." are estimates.

| Part | Qty | About ₹ |
|---|---|---|
| **Electronics** | | **2,520** |
| Seeed XIAO nRF52840 with Wio-SX1262 kit, antenna included ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1 | 1,519 |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, at most 50.5 mm long over everything ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 1 | 339 |
| MAX30102 board, "MH-ET LIVE" type, **with a pad to choose 1.8 V or 3.3 V pull-ups**. Shops list MAX30102 boards at about ₹140 to 270 | 1 | 200 (est.) |
| OLED screen 0.96 inch, 128 × 64, I2C, 4 pins, SSD1306 ([Probots](https://probots.co.in/0-96-inch-128-x-64-spi-i2c-4pin-oled-blue-display-module-ssd1306-controller.html), ₹209 plus GST) | 1 | 247 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 1 | 149 |
| Push switch 12 × 12 × 7.3 mm with a square stem, sold in packs of 5 to 10 | 1 pack | 50 |
| TP4056 charger board, USB-C, with protection ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which stops charging when the cell is too hot or cold. Nobody has made or tested that one yet | 1 | 18 |
| **Case and assembly** | | **250 (est.)** |
| PETG filament, about 85 g | | 110 |
| M2.5 × 8 mm screws: 8 pan head, 8 countersunk | | 40 |
| Thin wire, heat-shrink, foam tape, glue | | 100 |
| **Only with the circuit board:** four M2 × 5 mm screws, two JST XH 4-pin plugs and sockets, one XH 2-pin, one PH 2-pin, two 1 × 7 pin rows, and [five small parts](hardware/pcb/fabrication/pulse_monitor_parts_list.csv). The board itself comes on top. Not in the totals above | | 150 (est.) |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

You also need a soldering iron, a multimeter, a USB-C cable and a USB charger.

**The sensor board matters.** Many cheap MAX30102 boards pull their signal wires up to 1.8 V. That is too low for the XIAO, and the screen on the same wires would push current back into the 1.8 V supply. Choose a board with the pad and set it to 3.3 V, or take the two 1.8 V pull-up resistors off. The screen's own pull-ups to 3.3 V then do the work.

**Measure the sensor board, the screen, the switch, the charger board and the contacts before you print.** Shops rarely state their sizes. The sensor board may be up to about 18 × 18.4 mm, and we placed its chip and the parts beside it from memory. If yours differ, change the sizes in [`hardware/source`](hardware/source).

## Printing

The STL files in [`hardware/stl`](hardware/stl) are already turned the right way up, and none needs supports. [The 3MF file](hardware/pulse_monitor_plate.3mf) holds all eight parts. [The STEP file](hardware/pulse_monitor.step) and [the parametric source](hardware/source) are there for changes.

| File | Copies | Notes |
|---|---|---|
| `case` | 1 | |
| `lid` | 1 | Prints face down |
| `tunnel` | 1 | Stands on its closed end. **Print it in black**, so that less room light gets through |
| `bar` | 1 | Presses the sensor board up against the tunnel |
| `clamp` | 1 | Holds the screen and the switch under the lid |
| `button` | 1 | 0.12 mm layers |
| `pack_shell`, `pack_cover` | 1 each | One more of each for a spare battery pack |

Use PETG or ASA, a 0.4 mm nozzle, 0.2 mm layers and 4 walls. Not PLA, because the charger gets warm and the pack's latch bends often. Print `tunnel` and `button` first and try them. Sand every edge of the tunnel that skin touches until it is smooth.

This case differs from the one of our other indoor sensors: it has no opening for a charging cable and no holes for wall screws, because it stands on a table. Don't mix the two. The battery pack is the same.

Print one battery pack first and try its latch. How it lets go was calculated, not tried.

## Wiring

The diagram is also in [a PDF](docs/wiring_diagram.pdf) for printing. Finish all soldering on the unit before the battery pack goes in.

**Cut one pin before you join the two boards.** By Seeed's board files, the radio board has a 10 kΩ resistor from D0 to 3V3 and a small button of its own on D0. The cut keeps D0 for our button alone, and we do it on every sensor.

1. Find D0 on the XIAO: the first pin on the left, with the USB socket at the top. Cut that pin flush with its black strip, so that it can't enter the radio board. If the strip isn't soldered yet, pull that one pin out instead.
2. Solder the button's wire to D0 on the XIAO itself, and the battery lead to the BAT pads underneath. Then plug the radio board on.
3. With no battery and no USB, measure between D0 and 3V3. If the meter shows about 10 kΩ, the pin still touches the radio board.

![Wiring diagram with every part named](docs/images/wiring.png)

| From | To |
|---|---|
| Pack +, through the contacts | XIAO BAT+ pad |
| Pack −, through the contacts | XIAO BAT− pad |
| 3V3 | Screen VCC, and sensor VIN |
| GND | Screen GND, sensor GND, and one leg of the switch |
| D6 | Screen SDA, and sensor SDA |
| D7 | Screen SCL, and sensor SCL |
| D0, on the XIAO itself, with its pin cut | The other leg of the switch, on the opposite corner |

Leave the sensor's other pins (INT, RD, IRD, 1.8 V) open. **Check the sensor board alone, before you wire it:** set the pad to 3.3 V, then measure from SDA and from SCL to its 3.3 V pin and to its 1.8 V pin. The lower resistance, usually a few kΩ, must be to 3.3 V.

In the pack: cell red to B+ and black to B− on the charger board, then OUT+ and OUT− to the flat half of the contacts.

The radio uses D1 to D5 and D8 to D10, so leave those free.

## Circuit board

The pictures of the board are [at the top of this page](#pulse-and-oxygen-spot-check).

The board replaces the wiring above. The radio boards are the same bought ones, the screen and the sensor stay on their own boards, and the program does not change.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/pulse_monitor_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

The files are in [`hardware/pcb`](hardware/pcb): the KiCad 9 project, and in [`fabrication`](hardware/pcb/fabrication) the gerber files for the board maker, the parts list, the placement file, the [schematic](hardware/pcb/fabrication/pulse_monitor_schematic.pdf) and the [assembly drawing](hardware/pcb/fabrication/pulse_monitor_assembly_drawing.pdf). Order 2 layers, 1.6 mm thick, with a lead-free finish. The sockets and the two radio boards are soldered by hand. The five small parts can be too, or the board maker fits them. Compare the kit's sizes with the board before you order: the height of the LoRa board's sockets and the length of the pins are our estimates.

| Socket | For | Pins, from pin 1 |
|---|---|---|
| J1, JST PH, 2 pins | Battery contacts in the case | +, − |
| J2, JST XH, 4 pins | Screen | GND, 3V3, SCL, SDA |
| J3, JST XH, 4 pins | Finger sensor | GND, 3V3, SCL, SDA |
| J4, JST XH, 2 pins | Button | D0, GND. Either way round works |

J2 and J3 have the same pins, so nothing happens if the two plugs are swapped. **The order of the pins on your screen and sensor boards will differ. Follow the names and not the positions.** The sensor board's pull-ups still have to go to 3.3 V.

What is better than the hand wiring: a transistor (Q1) keeps a reversed battery away from the XIAO, and D0 does not reach the LoRa board, so **no pin has to be cut**. Still check the battery's polarity with a meter.

To build it:

1. Solder the small parts, then the sockets.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Plus and minus are marked on the XIAO and on the board. Put the XIAO on with the wires through the two inner holes. Check that they don't touch each other or other pads, solder the 14 pins and the two wires, and cut them to 2 mm or less.
3. Solder two 1 × 7 pin rows for the LoRa board. Plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna. Never plug the LoRa board straight onto the XIAO in this version.
4. Before any power, check with a meter that these are not joined: BAT+ and GND, 3V3 and GND, 5V and GND.
5. Power it from USB first, without the battery, and load the program. Unplug USB, check the battery's polarity with a meter, and only then use the pack.
6. Screw the board to the four posts in the case with M2 × 5 mm screws. **Not longer:** they could come through the floor. Plug everything in before you close the lid, with the screen's wires behind the LoRa board and none in front of the tunnel's window.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **Fit the antenna before you power the radio, and take the battery pack out before you connect USB.** The XIAO's USB socket is inside the case, so the lid has to come off for this.

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0** and **U8g2**.
3. Decide whether readings may leave the unit. With `SEND_READINGS = false` in [`config.h`](firmware/pulse_monitor/config.h), they stay on the screen. See [privacy](#limits-and-cautions).
4. Open `firmware/pulse_monitor`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

The receiver needs the version from 25 December 2026 or later to show the names of the readings.

## Assembly

These steps are for the hand wiring. With the circuit board, solder plugs to the ends of the wires, leave out the D0 cut, and screw the board in at step 9.

![Underside of the lid, with the clamp on the left and the sensor's bar on the right](docs/images/lid_underside.png)

1. Cut the D0 pin and check it, as described under [Wiring](#wiring). Solder thin wires, about 8 cm long, straight to the screen, the sensor board and two opposite legs of the switch. Do not fit pin headers: they are too tall. Leave no sharp solder tips on the sensor's side that faces the finger.
2. Screw the tunnel onto the lid from below, with four countersunk screws. Its open end faces the battery pack.
3. Lay the lid face down. Set the sensor board into its opening with the chip towards the tunnel, so that the chip sits in the small window. **It must not stand out into the tunnel.**
4. Put foam tape 1 to 1.5 mm thick on the bar, and screw it down over the board with two pan head screws, gently. The foam also keeps the bar off the solder joints.
5. Drop the button into its hole, rim up. Lay the screen face down over the window, and hold it with two thin strips of double-sided tape on the edge of the glass.
6. Put foam tape about 1 mm thick on the clamp's two rails. Set the switch between the two small fences, stem up. Turn the clamp over onto the lid, and fix it with three pan head screws, gently, because the screen is glass.
7. Glue the spring half of the contacts into the tower in the case, and lead its wires into the electronics bay.
8. Build the pack: tape the cell and the charger board into the shell, solder them, glue the flat half of the contacts into the cover, and close it with three pan head screws. **Before you glue the contacts, check with a meter that plus meets plus, and that the magnets attract.** No screw may touch the cell.
9. Fix the radio stack under the middle of the lid with foam tape. Stick the antenna flat along the long wall, away from the battery.
10. Do the [electronics check](#checking-the-electronics) on USB power. Then unplug USB, close the lid with four countersunk screws, and snap the pack in.

![The pack lifted out, and the lid raised](docs/images/pack_out.png)

## Checking the electronics

This needs nobody's finger, and shows only that the parts work together. It says nothing about whether a reading is right.

1. On USB power with the lid off, press the button. The screen must say **Unplug the cable**. This is meant to be so: it must never measure while a charger is connected.
2. Unplug USB, snap the pack in, and press the button. The screen must say **Put a finger in**, and the sensor glows faintly red. If it says **Sensor fault**, check the four wires and the 3.3 V pad.
3. Leave the tunnel empty. After 30 seconds the screen must go dark. **If it shows a number with nothing in it, stop and do not use the unit.**
4. Cover the sensor with a folded piece of white paper and hold it still. It must end with **No clear reading**, not with a number.

If a real finger later gives a weak signal every time, compare `FINGER_COUNTS` in `config.h` with your sensor. If the pulse trace is clear but the check still never ends, the board's two lights may be swapped: try `RED_FIRST = false`.

## Using it

1. Take off nail polish, warm the hand, and sit still for a few minutes.
2. Press the button.
3. Put the index finger into the tunnel, nail up, as far as it goes. Rest the hand on the battery pack. Press lightly.
4. Hold still. A check takes about 10 to 20 seconds.
5. Read the numbers. They stay for 30 seconds. Press again at any time to stop, or for a new check.

![Six screens: put a finger in, measuring, a reading, a reading outside the limits, no clear reading, and a weak signal](docs/images/screens.png)

| Screen | Meaning |
|---|---|
| **Pulse**, and **Oxygen, rough** | The last looks agreed with each other. That does not make them right |
| **Outside your limits. Unwell? Get help now.** | At least one number is outside the limits that you set |
| **No clear reading** | The signal was weak or restless, or the numbers did not agree. It also says this for oxygen below 70%. **It is not a sign that all is well** |
| **Weak signal** | Little blood in the finger, often from cold. Warm it |
| **Unplug the cable** | It never measures on USB power |
| **Battery low** | Snap the pack out and charge it |
| **Sensor fault** | The sensor does not answer |

At the bottom it says **Sent** once the receiver has the reading. Over LoRaWAN, "Sent" only means that it went out. In both cases it does not mean that a person has seen it.

### What it reports

| Name | Meaning |
|---|---|
| `pulse_bpm` | Heartbeats a minute. Only sent right after a check |
| `oxygen_percent` | The rough oxygen number. Only sent right after a check |
| `alarm` | Sent with a reading that was outside the limits |
| `count` | Checks with a reading since the battery was put in |
| `sensor_fault` | The sensor does not answer |
| `battery_mv`, `battery_low` | its battery |

While it rests, it reports every 12 hours that it is still there, without any reading.

### Settings

They can be changed on the receiver's web page, from a LoRaWAN gateway and over USB. For USB, take the pack out and the lid off, open the Arduino IDE's Serial Monitor with line ending "New Line", and type `help`.

| Name | First value | Meaning |
|---|---|---|
| `low_pulse` | 50 | A pulse below this is outside the limits |
| `high_pulse` | 120 | A pulse above this is outside the limits |
| `low_oxygen_percent` | 94 | An oxygen number below this is outside the limits |
| `period_s` | 43200 | Seconds between the "still there" reports |

**The first values are examples and not medical advice.** What is normal differs with age, illness and height above the sea. Ask a doctor.

### To charge it

Take the finger out. Press the latch at the pack's end and lift the pack out. Connect any USB-C cable and charger. Charge it where you can see it. A full charge takes about two to three hours. Some of these charger boards do not work with a USB-C to USB-C cable: use a USB-A to USB-C one then.

### To clean it

Take the pack out. Wipe the tunnel with a cloth that is slightly damp with 70% isopropyl alcohol, and let it dry fully. Do not spray or dip it. A printed surface has fine grooves that cannot be made truly clean, so keep one unit for one person, and don't put a finger with a wound or a skin infection into it.

## Battery life

These are estimates for a new 1800 mAh cell, of which about 1500 mAh are used. Nothing has been measured.

| | About |
|---|---|
| One check: 20 seconds of measuring at 35 mA, then 30 seconds of screen at 25 mA | 0.4 mAh |
| Resting: chip and radio, screen asleep, looking at the button ten times a second | 1 to 2 mAh a day |
| Resting: the regulators on the sensor board, taken as 55 µA (a guess) | 1.3 mAh a day |
| The cell's own loss, taken as 3% a month | 1.8 mAh a day |

That is about **10 months** at one check a day, and about **7 months** at five. Take the pack out if it will not be used for months.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The firmware is set to India's IN865 band. For another country, change `LORAWAN_REGION` in `config.h`, and check that your antenna and the home receiver's frequency are allowed there.

1. With the pack out and the lid off, connect USB and type `show` to see its DevEUI. Register it as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.

| JSON, with the formatter | Bytes | What it does |
|---|---|---|
| `{"low_oxygen_percent": 92}` | `00 35 B8 01` | Changes that limit |
| `{"low_pulse": 45}` | `00 33 5A` | Changes that limit |
| `{"high_pulse": 130}` | `00 34 84 02` | Changes that limit |
| `{"period_minutes": 720}` | `00 01 80 A3 05` | Minutes between the usual reports, 1 to 720 |
| `{"link": "receiver"}` | `02` | Go back to the home receiver |

It listens only after it has sent something, so a change can take up to 12 hours. Press the button and make a check to speed it up.

## Limits and cautions

- **Oxygen can be wrong without any sign of it.** The formula in [`config.h`](firmware/pulse_monitor/config.h) is an example that Maxim (now Analog Devices) published for its sensors. It was not made for this sensor board, this tunnel or your skin.
- **Skin color.** Even certified oximeters are [less accurate on dark skin](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC10391744/). An uncalibrated one has to be expected to be worse.
- **Other things that mislead it:** cold hands, poor circulation, thick skin, nail polish and artificial nails, henna or dirt on the finger, tremor, bright light, and smoking. After carbon monoxide poisoning, an oximeter like this can show a normal number while a person is in danger.
- **Movement.** In our computer tests with made-up signals, the pulse stayed right or was refused, but movement still let a few wrong oxygen values through, more than 4 points off.
- **Irregular heartbeats** often give no reading. The unit can't recognize any heart condition.
- **Not for babies, children or anybody who can't look after themselves.** The tunnel is made for an adult's index finger.
- **It is not an alarm.** Nothing beeps, and a report can get lost. Do not rely on it to call anyone.
- **Magnets.** The battery contacts hold small magnets. Keep the unit and the loose pack at least 15 cm away from a pacemaker or another implanted device, and don't use it at all if the person's doctor advises against it. Keep loose magnets and small parts away from children: swallowed magnets are an emergency.
- **The lights.** The infrared light can't be seen. The program keeps both lights under a quarter of what the chip allows and switches them off after two minutes at the latest, but don't look into the sensor from close by. Take the finger out if it ever feels warm.
- **Battery.** The hand rests on the battery pack. Don't use the unit when the pack is warm, swollen, dented or damaged. Never use a cell without protection. Do not carry a loose pack with keys or coins, because its contacts are live. Let someone experienced help with the lithium cell.
- **Don't get round the charging rule.** Do not open the case wall for a cable, and never run it from a power bank or charger with a finger in it. A faulty charger can put mains voltage on its output.
- **Dry places only.** The case does not keep out water.
- **Strength.** The battery pack and its latch come from our shared indoor case, where a simulation in PETG at 40 °C gave them at least twice the strength for a 20 N pull. A poor print can still break. Nothing else was simulated, because nothing carries weight. Don't lean on the tunnel, lift the unit by it, or hang the unit on a wall.
- **Privacy.** Readings are health data about a person. Ask that person before you send or store them. Reports to the home receiver are signed, so they cannot be forged without your key, but they are **not encrypted**: anybody nearby with a LoRa radio could read them. LoRaWAN encrypts them on the way to your network server. `SEND_READINGS = false` keeps them on the screen.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the pulse monitor and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 145 x 140 x 100 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

This repository is meant as a starting point that a company can take further. For a health product that is a long way, and it has to begin with the medical rules, not end with them.

- **Still untested:** everything physical. First print one, check the fit, measure the current and the temperature at the sensor, and look at real signals.
- **Calibrate and prove the oxygen reading.** That takes a study with volunteers in a specialized laboratory, against blood samples, under ethical approval, and with enough people of every skin tone. Never try low oxygen on people yourself. A bench simulator can check the electronics, but it can't replace the study.
- **Sensor:** a certified sensor module or a transmissive finger clip with a known optical design, a black light-tight and skin-safe molded tunnel that can be disinfected, and a contact that presses the same way each time.
- **Signal processing:** movement detection with an accelerometer, a signal quality number, tests with recorded data from real people, and a wider range of heart rhythms.
- **Hardware:** one circuit board with its own certified radio module and the sensor chip on it, with proper level shifting, a battery gauge, a sensor supply that can be switched off, and a hardware limit on the light's current and time.
- **Privacy and security:** encrypted home reports, a key of its own for each unit, signed updates, and the rules for health data, such as India's Digital Personal Data Protection Act.
- **Medical approvals to look at,** with a specialist: in India, a CDSCO licence under the Medical Devices Rules, 2017 (sources disagree on whether an oximeter is class B or C, so ask CDSCO). Elsewhere, for example FDA clearance or the EU's Medical Device Regulation.
- **Standards to look at,** in their current editions: ISO 80601-2-61 for pulse oximeters, IEC 60601-1 with 60601-1-2 and 60601-1-11 for electrical safety, interference and home use, ISO 14971 for risk, ISO 13485 for quality, IEC 62304 for software, IEC 62366-1 for ease of use, ISO 10993 for skin contact and IEC 62471 for the lights.
- **Other approvals:** WPC equipment type approval for the radio, BIS registration for the battery (IS 16046), UN 38.3 for shipping cells, and e-waste and battery waste rules. For the LoRaWAN name, certification by the LoRa Alliance.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/pulse_monitor`](firmware/pulse_monitor) | The program. `pulse_monitor.ino`, `pulse_logic.h`, `max30102.h` and `screen.h` belong to this unit. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the parametric source, and the circuit board in [`pcb`](hardware/pcb) |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib) (MIT) and [U8g2](https://github.com/olikraus/U8g2_Arduino) (BSD 2-clause; its fonts have their own free licenses).
