#!/usr/bin/env python3
"""Makes the ground texture and model.sdf of the apex7_field world (needs numpy and Pillow).

The ground has detail at many sizes, so a camera finds corners both from 2 m and from 100 m. Far
buildings give the side cameras something to see. The same seed gives the same field.
"""

import math
import os

import numpy as np
from PIL import Image, ImageDraw

SIZE_M = 500.0      # side of the textured ground
PIXELS = 8192       # side of the texture
SEED = 7

HERE = os.path.dirname(os.path.abspath(__file__))


def noise(rng, cell_m):
    """Smooth random values in [-1, 1] with features of about `cell_m` metres."""
    cells = max(2, int(SIZE_M / cell_m))
    small = Image.fromarray(rng.uniform(-1, 1, (cells, cells)).astype(np.float32), mode='F')
    return np.asarray(small.resize((PIXELS, PIXELS), Image.BICUBIC), dtype=np.float32)


def patches(draw, rng, count, side_m, shade):
    """Draws `count` rotated rectangles with sides in `side_m` and grey levels in `shade`."""
    px = PIXELS / SIZE_M
    for _ in range(count):
        cx, cy = rng.uniform(0, PIXELS, 2)
        w, h = rng.uniform(*side_m, 2) * px / 2
        a = rng.uniform(0, math.pi)
        c, s = math.cos(a), math.sin(a)
        corners = [(cx + x * c - y * s, cy + x * s + y * c)
                   for x, y in ((-w, -h), (w, -h), (w, h), (-w, h))]
        draw.polygon(corners, fill=int(rng.uniform(*shade)))


def texture(rng):
    base = np.full((PIXELS, PIXELS), 112.0, dtype=np.float32)
    for cell_m, amplitude in ((40.0, 28.0), (8.0, 18.0), (1.5, 14.0), (0.3, 12.0)):
        base += amplitude * noise(rng, cell_m)
    image = Image.fromarray(np.clip(base, 0, 255).astype(np.uint8), mode='L')
    draw = ImageDraw.Draw(image)
    patches(draw, rng, 700, (5.0, 18.0), (60, 180))      # fields and roofs
    patches(draw, rng, 6000, (1.0, 4.0), (40, 220))      # cars, rocks, bushes
    patches(draw, rng, 30000, (0.25, 0.9), (30, 230))    # small detail
    px = PIXELS / SIZE_M
    for _ in range(14):                                   # roads
        start, end = rng.uniform(0, PIXELS, 2), rng.uniform(0, PIXELS, 2)
        draw.line([tuple(start), tuple(end)], fill=int(rng.uniform(55, 80)), width=int(5 * px))
        draw.line([tuple(start), tuple(end)], fill=210, width=int(0.3 * px))
    grey = np.asarray(image, dtype=np.float32)
    # A slight earth tint. The flight cameras are monochrome.
    return Image.fromarray(np.stack([np.clip(grey * f, 0, 255).astype(np.uint8)
                                     for f in (1.04, 1.0, 0.9)], axis=-1), mode='RGB')


def box(name, x, y, sx, sy, sz, yaw, colour):
    r, g, b = colour
    return (f'      <visual name="{name}">\n'
            f'        <pose>{x:.2f} {y:.2f} {sz / 2:.2f} 0 0 {yaw:.3f}</pose>\n'
            f'        <geometry><box><size>{sx:.2f} {sy:.2f} {sz:.2f}</size></box></geometry>\n'
            f'        <material><ambient>{r:.2f} {g:.2f} {b:.2f} 1</ambient>'
            f'<diffuse>{r:.2f} {g:.2f} {b:.2f} 1</diffuse></material>\n'
            f'      </visual>\n')


def model(rng):
    visuals = ''
    # Buildings stay 45 m or more from the start, outside the low flight.
    for i in range(140):
        radius, angle = rng.uniform(45, 230), rng.uniform(0, 2 * math.pi)
        base = rng.uniform(0.2, 0.9)
        visuals += box(f'building{i}', radius * math.cos(angle), radius * math.sin(angle),
                       rng.uniform(4, 14), rng.uniform(4, 14), rng.uniform(3, 18),
                       rng.uniform(0, math.pi),
                       (base, base * rng.uniform(0.8, 1.0), base * rng.uniform(0.7, 1.0)))
    return f'''<?xml version="1.0"?>
<sdf version="1.9">
  <model name="apex7_field">
    <static>true</static>
    <link name="link">
      <visual name="ground">
        <geometry><plane><normal>0 0 1</normal><size>{SIZE_M} {SIZE_M}</size></plane></geometry>
        <material>
          <ambient>1 1 1 1</ambient>
          <diffuse>1 1 1 1</diffuse>
          <specular>0.1 0.1 0.1 1</specular>
          <pbr><metal>
            <albedo_map>model://apex7_field/materials/textures/field.png</albedo_map>
            <metalness>0</metalness>
            <roughness>0.9</roughness>
          </metal></pbr>
        </material>
      </visual>
      <visual name="far_ground">
        <pose>0 0 -0.2 0 0 0</pose>
        <geometry><plane><normal>0 0 1</normal><size>4000 4000</size></plane></geometry>
        <material><ambient>0.35 0.36 0.3 1</ambient><diffuse>0.35 0.36 0.3 1</diffuse></material>
      </visual>
{visuals}    </link>
  </model>
</sdf>
'''


def main():
    rng = np.random.default_rng(SEED)
    os.makedirs(os.path.join(HERE, 'materials', 'textures'), exist_ok=True)
    texture(rng).save(os.path.join(HERE, 'materials', 'textures', 'field.png'), optimize=False)
    with open(os.path.join(HERE, 'model.sdf'), 'w', encoding='utf-8') as file:
        file.write(model(rng))
    with open(os.path.join(HERE, 'model.config'), 'w', encoding='utf-8') as file:
        file.write('<?xml version="1.0"?>\n<model>\n  <name>apex7_field</name>\n'
                   '  <version>1.0</version>\n  <sdf version="1.9">model.sdf</sdf>\n</model>\n')


if __name__ == '__main__':
    main()
