"""Noise monitor board for the shared indoor case. x and y are the case's own (as in case.part.txt)."""
from boardkit import Board, run
b = Board("noise_monitor", "Noise monitor board",
          outline=[(-32.4, 41.7), (-31.2, 41.7, .5), (-31.2, 44.2), (-25.2, 44.2), (-25.2, 41.7, .5), (32.4, 41.7), (32.4, 70.7), (-32.4, 70.7)],
          radius=0.6, holes=[(29.6, 43.9, 2.2), (-21.0, 43.9, 2.2), (-20.2, 59.6, 2.2)],
          notes=["Pins as in noise_monitor.ino: D0 word select, D6 clock, D7 data.",
                 "The microphone board stays in the lid, behind the sound hole. Join SEL (L/R) to GND on it."])
b.core(xiao=(4.5, 57.0), wio=(23.1, 57.0), rot=0, d0="WORD_SELECT", d6="CLOCK", d7="DATA")
b.battery(plug=(-29.2, 48.0), fet=(19.6, 64.2), res=(24.4, 64.2))
b.radio_caps(c10u=(19.6, 60.4), c100n=(24.4, 60.4))
B = "Microphone board (I2S, 3.3 V)"
b.jst("J2", "XH", 5, "MICROPHONE", {1: "+3V3", 2: "GND", 3: "WORD_SELECT", 4: "CLOCK", 5: "DATA"}, (-18.0, 66.3), 0,
      {1: "3V", 2: "G", 3: "WS", 4: "CK", 5: "SD"}, B)
b.cap("C3", "100nF", {1: "+3V3", 2: "GND"}, (-27.8, 62.4), 0, block=B)
run(b)
