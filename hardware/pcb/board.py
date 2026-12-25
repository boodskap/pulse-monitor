"""Pulse and oxygen monitor board for this product's own case. x and y are the case's own (as in case.part.txt)."""
from boardkit import Board, run
# The clamp, the screen and the switch hang low over the left side, and the sensor's bar over the right side.
# So the modules stand between them, and only flat parts or nothing lie below the clamp.
b = Board("pulse_monitor", "Pulse and oxygen monitor board",
          outline=[(-24.0, 41.7), (32.4, 41.7), (32.4, 48.0, .5), (38.9, 48.0, .3), (38.9, 80.3), (32.4, 80.3, .5), (32.4, 86.7), (-4.4, 86.7), (-4.4, 63.0, .5), (-24.0, 63.0)],
          radius=0.6, holes=[(29.6, 43.9, 2.2), (-21.0, 43.9, 2.2), (-20.2, 59.6, 2.2), (28.0, 82.6, 2.2)],
          texts=[("SENSOR", 28.2, 60.4), ("NOT A MEDICAL DEVICE", -13.9, 51.5, {"size": 0.9})],
          notes=["Pins as in pulse_monitor.ino: D0 button to GND (pull-up inside the chip), D6 SDA, D7 SCL.",
                 "The sensor board's pull-ups must go to 3.3 V, not to its own 1.8 V.", "NOT A MEDICAL DEVICE."])
b.core(xiao=(8.0, 51.8), wio=(8.0, 70.4), rot=90, d0="BUTTON", d6="SDA", d7="SCL")
b.battery(plug=(22.0, 45.6), fet=(22.8, 57.6), res=(22.8, 53.4))
b.radio_caps(c10u=(3.6, 72.6), c100n=(3.6, 68.0))
# Both have the same order of pins, so that nothing happens if the two plugs are swapped
B = "Screen and finger sensor, on the same two signal wires"
PINS, NAMES = {1: "GND", 2: "+3V3", 3: "SCL", 4: "SDA"}, {1: "G", 2: "3V", 3: "CL", 4: "DA"}
b.jst("J2", "XH", 4, "SCREEN", PINS, (35.2, 67.4), 90, NAMES, B)
b.jst("J3", "XH", 4, "SENSOR", PINS, (35.2, 51.0), 90, NAMES, B)
b.cap("C3", "10uF", {1: "+3V3", 2: "GND"}, (27.8, 54.0), 90, "0805", "X5R 10 V", B)
b.jst("J4", "XH", 2, "BUTTON", {1: "BUTTON", 2: "GND"}, (4.0, 83.7), 0, None, "Button")
run(b)
