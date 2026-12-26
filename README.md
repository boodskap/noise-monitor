# Noise Monitor

A small battery sensor that you can print and build yourself. It tells you how loud a room is, and warns when it stays loud for long. It measures loudness only: **it never stores or sends sound.**

| Closed | Battery pack tipped out to charge |
|---|---|
| ![The closed noise monitor, with one small sound hole in the lid](docs/images/closed.png) | ![The battery pack tipped out of the case](docs/images/pack_out.png) |

The case is 83 × 75 × 24 mm, plus 1.4 mm where the latch holds on.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes. Companies are welcome to take it further: see [To make this a product](#to-make-this-a-product).
>
> Its levels are a guide. They are not a calibrated measurement, and not evidence for a complaint, a court or safety at work.

## What it does

- **Two numbers every quarter of an hour:** the average loudness, and the loudest moment it heard, both in dB(A). That scale follows how people hear.
- **Warns about noise that lasts.** A slammed door does not set it off, but ten loud minutes do.
- **Keeps no sound.** [More below](#what-happens-to-the-sound).
- **Runs for months on one charge.** The battery pack snaps out and charges from a standard USB charger and cable. [More below](#battery).
- **Uses the home receiver or LoRaWAN.** It reports to the [LoRa Receiver](https://github.com/boodskap/lora-receiver), which can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform, or to a LoRaWAN gateway. You can switch later without opening it.

```mermaid
flowchart LR
  A[Sound in the room] --> B[Loudness worked out inside]
  B -- numbers over LoRa --> R[Home receiver]
  B -- numbers over LoRaWAN --> G[Gateway and network server]
  R -- home Wi-Fi --> S[Boodskap]
  G --> S
```

Some uses: how noisy the bedroom is at night, whether the study is quiet enough, when the generator or the neighbour's music runs, or a reminder that the TV has been loud for long.

## What happens to the sound

1. Every 30 seconds the microphone wakes and the program listens for one second.
2. It turns the sound into loudness as it comes in. Two small buffers take turns. Each holds 31 thousandths of a second, too short for a word, and is overwritten at once. Both are wiped at the end of the second.
3. Only sums remain. From them come the average and the loudest eighth of a second.
4. A report holds four values: average, loudest, whether it has been loud for long, and whether the microphone works. There is no command that gives out sound, by radio or by USB.

You can check this in [`microphone.h`](firmware/noise_monitor/microphone.h) and [`loudness.h`](firmware/noise_monitor/loudness.h). A different program on the same parts could record, so build it from source that you trust.

Loudness by itself still tells something, such as when people are at home. **Tell the people in the room that it is there and what it measures,** and do not put it in somebody else's room without asking them.

## How it fits together

![Cutaway of the noise monitor on a wall, with the microphone behind the lid's small hole, the radio and the battery pack](docs/images/cutaway.png)

![Exploded view of the noise monitor with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model. Small details on the bought boards are simplified, and the wires, screws, antenna and battery contacts are not drawn.

## Parts and cost

About **₹2,800** before delivery. Prices were listed by Indian shops in December 2026, and those marked "est." are our estimates. Check them before you buy. The home receiver is separate and costs about ₹3,100. One receiver serves all your sensors.

| Part | About ₹ |
|---|---|
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| I2S microphone board with a ZTS6672 ([QuaintByte, pack of three](https://www.amazon.com/dp/B0HCPV36M8)), or with an ICS-43434 ([PCB Cupid](https://shop.pcbcupid.com/product/gs001)). The price is for the second | 499 |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, at most 50.5 mm long over everything ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| TP4056 charger board, USB-C, with protection: B+, B−, OUT+ and OUT− pads ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which stops charging when the cell is too hot or cold. Nobody has made or tested that one yet | 18 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| M2.5 × 8 mm screws: 3 pan head, 4 countersunk | 30 (est.) |
| Wall screws with plugs: 2 of 4 mm with pan head, 2 of 3.5 mm countersunk | 20 (est.) |
| About 65 g of PETG or ASA filament | 75 (est.) |
| Wire, heat-shrink tube, mounting tape, 1 mm double-sided foam tape, epoxy | 150 (est.) |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

The [circuit board](#circuit-board) and its small parts are not in this price. It also needs three M2 × 5 mm screws.

**Which microphone.** Two boards fit the same wires and the same program. Both fall asleep by themselves when their clock stops, and the makers of both set the sensitivity to within 1 dB.

| Microphone | Asleep | Supply |
|---|---|---|
| **ZTS6672** by ZillTek, the one to design with | up to 0.03 mA | Distributors list it as a current part, and we found no notice that it is ending. Ask ZillTek to confirm that before you order in numbers. We found one shop that sells it on a board, abroad, and none in India |
| **ICS-43434** by TDK, a stand-in for a first unit | about 0.012 mA | Discontinued by its maker, but Indian shops still have boards |

Neither has been tried on real hardware yet. Other common boards do not suit: the **INMP441** takes about 0.8 mA while it waits, which would empty the battery in about two months, and the SPH0645, MP34DT05 and MP34DT06 are out of production too.

## Printing

> [!TIP]
> Measure the spring contacts, the charger board and the battery cell before you print. Their sellers do not state every size. If yours differ, change `contact_l` and `contact_w` in [`case.part.txt`](hardware/source/case.part.txt) and `board_l` in [`pack.part.txt`](hardware/source/pack.part.txt). The pack is made for a cell of 50 × 34 × 10 mm and leaves about 2 mm above it, because these cells vary and swell a little with age. Do not press in a larger one. The recess in the lid takes a microphone board of up to about 24 × 18 mm.

Use PETG or ASA with 4 walls and 0.2 mm layers. Nothing needs supports, and the files already lie the right way up. The lid lies on its face and is printed solid, so that it does not rattle or hum. PLA is not a good choice, because the charger gets warm and the latch bends often.

| File in [`hardware/stl`](hardware/stl) | Copies |
|---|---|
| `case.stl`, `lid.stl` | 1 each |
| `pack_shell.stl`, `pack_cover.stl` | 1 each, and 1 more of each for a spare pack |

[`noise_monitor_plate.3mf`](hardware/noise_monitor_plate.3mf) holds all four parts together, and [`noise_monitor.step`](hardware/noise_monitor.step) is for changing them in a CAD program.

## Wiring

![Wiring diagram with every part named](docs/images/wiring.png)

There is also a [PDF to print](docs/wiring_diagram.pdf).

| From | To |
|---|---|
| Battery pack +, − | XIAO BAT+, BAT− pads |
| Microphone board 3V (or VDD) | 3V3 |
| Microphone board GND, and SEL (or L/R) | GND |
| Microphone board LRCL (or WS) | D0 |
| Microphone board BCLK (or SCK) | D6 |
| Microphone board DOUT (or SD) | D7 |

The microphone runs on 3.3 V. Do not connect it to 5V or to the battery. The radio board uses D1 to D5 and D8 to D10, so leave those free. Pin D0 needs [a cut first](#cut-pin-d0-before-you-join-the-two-boards). The BAT pads are under the XIAO: solder that lead before the radio board covers them. Keep the microphone's wires under about 10 cm.

### Cut pin D0 before you join the two boards

The radio board has a 10 kΩ resistor from D0 to 3V3 and a small button from D0 to GND. The microphone's wire must not share them.

1. Hold the XIAO with its USB socket at the top. D0 is the first pin on the left. Cut that one pin flush with its black strip, so that it cannot enter the radio board. If the strip is not soldered yet, pull that pin out of it instead. Wear glasses, because the end flies off.
2. Join the two boards. With no battery and no USB, measure between D0 on the XIAO and 3V3. The meter must **not** show about 10 kΩ. If it does, the pin still touches the radio board.
3. Only then solder the microphone's wire to D0 on the XIAO itself.

## Circuit board

The pictures of the board are [at the top of this page](#noise-monitor).

The board replaces the wiring above, and the hand wiring stays the other way to build it. The radio boards are the same bought ones, and the program does not change. The microphone board stays in the lid, behind the sound hole, and gets a plug.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/noise_monitor_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

The pictures of the radio boards are simplified. Not confirmed from a maker's drawing: the height of the LoRa board's sockets (8.5 mm assumed), the thickness of both radio boards (1.2 mm assumed) and the length of their pins. Measure a kit before you order.

**Files** in [`hardware/pcb`](hardware/pcb): a KiCad 9 project, [the files for the board maker](hardware/pcb/fabrication/noise_monitor_gerbers.zip), [parts list](hardware/pcb/fabrication/noise_monitor_parts_list.csv), [placement](hardware/pcb/fabrication/noise_monitor_placement.csv), [schematic](hardware/pcb/fabrication/noise_monitor_schematic.pdf) and [assembly drawing](hardware/pcb/fabrication/noise_monitor_assembly_drawing.pdf).

**To order:** 2 layers, 1.6 mm thick, lead-free finish. The shop part numbers in the parts list are empty on purpose, because we could not check them.

| Plug | For |
|---|---|
| J1 BATTERY, JST PH, 2 pins | The lead from the spring contacts. **Check plus and minus with a meter first.** A transistor (Q1) keeps a reversed battery away from the XIAO |
| J2 MICROPHONE, JST XH, 5 pins | 3V to 3V (VDD), G to GND, WS to LRCL (WS), CK to BCLK (SCK), SD to DOUT (SD). Join SEL to GND on the microphone board itself |

**To put it together:**

1. Solder the small parts (Q1, R1, C1 to C3), or have the board maker do it, and then the two plugs. The small parts under the LoRa board have to go on before it.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Put the XIAO on with these wires through the two inner holes, plus to plus. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them short.
3. Solder two rows of 7 pins for the LoRa board, and plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
4. With no battery and no USB, check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
5. Power it from USB first, without the battery, and load the program. Then unplug USB, check the battery's polarity, and plug it in.
6. Cut all pins under the board to 2 mm or less. Put the two wall screws at the ends of the case in first, because their heads lie under the board. Then fix the board on its three posts with **M2 × 5 mm screws**. Longer ones can come through the case.

**D0 needs no cut here.** The board does not join it to the LoRa board. Never plug the LoRa board straight onto the XIAO when you use this board.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**. The microphone needs no library.
3. Open `firmware/noise_monitor`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

A green light on the XIAO blinks once when it starts. Five red blinks mean that the radio was not found.

## Putting it together

These steps are for hand wiring. With the [circuit board](#circuit-board), steps 1 to 3 and 6 to 8 stay the same, and its own steps take the place of 4 and 5.

First [cut pin D0](#cut-pin-d0-before-you-join-the-two-boards), load the firmware and try everything on the table.

![Inside of the case: the microphone board at its height under the lid, and the radio beside it](docs/images/inside.png)

1. Solder five short wires to the microphone board from the side with the parts, and join SEL to GND on the board. Trim what sticks out on the other side. **Keep flux, glue and air spray away from the small hole in the board,** because it leads straight into the microphone.
2. Punch a 5 mm hole into a piece of foam tape, and stick it around the board's small hole, clear of the solder joints. Stick the board into the recess of the lid. Look through the lid's hole: the board's hole should be in the middle. Never poke anything into it. The tape has to seal all round, so that sound comes only from outside.
3. Glue the spring half of the contacts into the case's tower, with its wires led out through the opening.
4. Solder everything as in the wiring diagram, and insulate every joint.
5. Screw the case to the wall first, with [all four screws](#where-to-put-it), because the two at the ends sit beside the radio. Then stick in the radio, with the antenna flat along the outer wall. Screw on the lid without pinching a wire.
6. Wire the pack, and finish all other soldering before the cell goes in: cell red to B+, black to B−, OUT+ and OUT− to the flat half of the contacts. Keep the cell's bare wires apart all the time, and do not solder onto the cell itself. No screw or wire end may touch the cell.
7. **Before you glue the pack's contacts, check with a meter that plus meets plus, and that the magnets attract.** Let this half find its place on the other one, and then glue it. Screw on the pack's cover.
8. Put the pack's two tabs into the slots, and press the other end down until it clicks.

## Where to put it

- On a wall in the room that you care about, away from fans, the AC's air stream, speakers and doors. Moving air sounds like noise to a microphone.
- Not on a ceiling, and not where somebody may pull at it: the battery pack has only one latch. In a computer simulation at 40 °C, the case's latch slot, the pack's cover and its tabs held a pull of 20 N (about 2 kg) with a factor of 2.3 or more. The case on its four wall screws held the same pull at the lid with a factor of 8. That is an estimate, and a poor print can break earlier.
- Not on a machine or a shelf that shakes.
- Fix it with **four screws**: two of 4 mm with pan heads under 5 mm high behind the battery pack, and two of 3.5 mm, countersunk, at the ends of the space for the electronics. With the two behind the pack alone, a pull at the lid can crack the case. Keep the small hole free of paint, stickers and dust.
- A hard wall reflects sound, so it can read a few dB more there than in the middle of the room.

## Check it

1. In a quiet room at night it should show roughly 30 to 40 dB(A). It cannot show much less than 30, because the microphone has noise of its own.
2. Play steady music or run a vacuum cleaner for some minutes. The next report should be clearly higher. Restart it to see a report at once.
3. To set it by a sound level meter, hold the meter next to the small hole in a steady noise, such as a fan a few metres away, for a whole report. Set `offset` to the difference: 25 adds 2.5 dB, and −10 takes off 1 dB. A phone app is only a rough comparison.
4. To try the warning, set `threshold` to 50 and `alarm_delay_min` to 1, and let music play.

## Setting it up

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The monitor has its own card there.
2. Open the card's settings to give it a name and to change how it works.

| Name | Meaning |
|---|---|
| `noise_db` | average loudness since the last report, in dB(A). As sound level meters do, it averages the energy, so a loud minute counts for more than many quiet ones |
| `noise_peak_db` | the loudest eighth of a second that it heard |
| `alarm` | whether it has been loud for long |
| `sensor_fault` | the microphone did not answer three times in a row, so look at its wires. The levels are then left out |
| `battery_mv`, `battery_low` | its battery |

### Settings

| Name | First value | Meaning |
|---|---|---|
| `period_s` | 900 | Time between reports. A warning is told at once |
| `threshold` | 75 | Loud above this level in dB(A), from 40 to 110 |
| `alarm_delay_min` | 10 | How long it has to be loud before it warns |
| `offset` | 0 | Added to both levels, in tenths of a dB |

Loud time counts up and quiet time counts down at the same pace, so a pause between two songs does not start it afresh. The warning ends after about half of `alarm_delay_min` in quiet. A normal talk is around 60 dB(A) and a vacuum cleaner around 75. Our 75 and 10 minutes are a starting point, not a health limit.

Change them on the receiver's web page, over LoRaWAN, or by USB: connect the XIAO, open the Arduino IDE's Serial Monitor with line ending "New Line", and type `help`. Closing the Serial Monitor starts the monitor again.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The firmware is set to India's IN865 band.

1. Over USB, type `show` to see the DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.
3. To change a setting, send a downlink on port 1, such as `{"threshold": 70}`. `{"link": "receiver"}` goes back to the home receiver.

## Battery

**Expected life: six to seven months on one charge.** This is a calculation and not a measurement. It takes 7 to 8 mAh a day from about 1500 usable mAh. Half of that is for listening, where we assume 4 mA for 1.2 seconds twice a minute. A weak radio link and a hot room shorten the life. **It needs the [cut at pin D0](#cut-pin-d0-before-you-join-the-two-boards).** Without it, a wire held low there would take another 8 mAh a day and halve the life. The [circuit board](#circuit-board) needs no cut. This program rests that pin high to avoid the loss even then, but nobody has measured that. With `LISTEN_EVERY_MS` at 60000 in [`config.h`](firmware/noise_monitor/config.h) it would be eight to nine months, but it then misses more.

There is no solar panel, because rooms are too dark for one. To charge:

1. Press the button at the pack's end toward the pack, and lift that end out. The monitor stays on the wall.
2. Plug a standard USB cable and charger into the pack's USB-C socket. It takes two to three hours.
3. Tabs in first, then press the other end down until it clicks.

A second pack avoids the gap. The receiver says when the battery is low. It cannot show that the pack is charging: the light on the charger board does that.

> [!WARNING]
> - Charge where you can see it, on a hard surface, at room temperature. The charger gets warm, so keep its slots open.
> - Do not carry a loose pack with keys or coins. Its contacts are live.
> - Do not use a swollen, dented or unprotected cell.
> - Keep the pack and loose contacts away from small children. The magnets are dangerous if swallowed.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.

## Limits and cautions

- **It listens for one second in thirty.** That suits noise that lasts. It misses most short sounds, such as one bark or one bang, so "loudest" means the loudest it happened to hear.
- **Not calibrated.** The microphone's maker states 1 dB for the bare part at one pitch. The lid's hole, the tape and the wall change that, and nobody has measured by how much.
- **Not for protecting hearing.** Noise of 85 dB(A) or more for hours can harm hearing, and so can short, very loud sounds. At work, use a proper sound level meter or dosimeter. Above about 115 dB the microphone reaches its limit and reads too low.
- **Not an alarm.** It does not recognise a crying baby, a smoke alarm, breaking glass or a call for help. Reports can get lost.
- **It does not know what it hears.** Its own case, a hand on it or air on the hole count as noise too.
- **A restart forgets.** The loud time starts again at zero after the battery pack was out or the USB port was used.
- **For dry rooms only.** The sound hole lets water in.
- **Privacy on the radio.** Readings to the home receiver are signed, so they cannot be forged without your key, but they are not encrypted: somebody nearby could receive the levels. LoRaWAN encrypts them.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the noise monitor and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 160 x 135 x 75 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

What is **untested**: everything on real hardware. That is reading the microphone, the level it shows, the fit of the printed parts, the latch and the contacts, the radio's range, and the battery life. The nRF52840 cannot make this microphone's signals with its own I2S unit, so the program uses the SPI unit in its place. That follows the data sheets, but is the first thing to try on a real board.

What to **improve**:

- A microphone that can listen while it sleeps, such as TDK's T5848, which its maker lists as in production. It takes about 0.02 mA while it waits for a loud sound, and then wakes the processor. So fewer loud moments are missed, and the battery lasts longer. It speaks I2S too, but needs 1.8 V, its levels are set 11 dB lower, and only the maker's costly test board carries it today. That suits a circuit board of your own.
- One circuit board with its own certified radio module and the microphone on it, with a dust and water membrane over the sound hole and a moulded rubber seal in place of foam tape.
- Calibration of each unit with an acoustic calibrator, with the result kept in the unit, and a measured correction for its case.
- Levels for day, evening and night, and the share of time above a limit. Those need a clock.
- A light that shows when it listens, and a switch that cuts the microphone's power.
- A battery pack with keyed contacts that cannot be shorted by a coin, a charger with a temperature sensor and a slower current, and a real fuel gauge.
- A key for each unit instead of one for all, encryption on the home link, and signed updates, so that nobody can load a program that records.

**Standards and approvals** to look at with a test laboratory. This list is a starting point and not legal advice:

| Subject | Where to look |
|---|---|
| Radio in India | Equipment type approval from the WPC wing, for the 865 to 868 MHz band |
| Radio elsewhere | RED with EN 300 220 in Europe, FCC Part 15 in the USA, which uses another band |
| Battery | IS 16046 / IEC 62133-2 and India's BIS registration, UN 38.3 for transport |
| Electrical safety and EMC | IEC 62368-1, EN 301 489 |
| Materials and waste | RoHS, and India's e-waste and battery waste rules |
| Connected products | ETSI EN 303 645 for security, LoRaWAN certification by the LoRa Alliance |
| Accuracy claims | IEC 61672 for sound level meters and IEC 60942 for calibrators, with tests by an accredited laboratory, NABL in India |
| Privacy | India's Digital Personal Data Protection Act, and rules on listening devices where it is sold. Have an independent expert confirm that no sound leaves the unit |

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/noise_monitor`](firmware/noise_monitor) | The program. `noise_monitor.ino`, `loudness.h` and `microphone.h` are about noise. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model in `source`, and the circuit board in `pcb` |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too.
