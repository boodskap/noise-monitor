"""Turns the 3D model upright, as it hangs on a wall, for the pictures in the README.

    python on_wall.py model.json model_on_wall.json

The front of the case then looks toward -y, and the battery pack is at the bottom.
"""
import json
import sys

source, target = sys.argv[1:3]
with open(source, encoding="utf-8") as f:
    model = json.load(f)
for body in model["bodies"]:
    m = body["matrix"]  # four columns of x, y, z and w
    for i in range(0, 16, 4):
        m[i + 1], m[i + 2] = -m[i + 2], m[i + 1]
with open(target, "w", encoding="utf-8") as f:
    json.dump(model, f)
