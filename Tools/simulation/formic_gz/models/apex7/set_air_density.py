#!/usr/bin/env python3
"""Sets the air density the apex7 model flies in. Run it before the simulator starts.

    python3 set_air_density.py --temperature 35 [--pressure 101325]
    python3 set_air_density.py --density 1.225       # back to the standard day

Gazebo's motor model takes no air density: its thrust constant holds for one density. This script
rewrites the values of model.sdf that grow with the density: the thrust constant, the rotor drag and
the rolling moment of all four motors. Thinner air means the motors spin faster to hover.
"""

import argparse
import os
import re

STANDARD_DENSITY = 1.225    # kg/m^3, 15 C at sea level
# The values of model.sdf at the standard density.
AT_STANDARD = {
    'motorConstant': 5.333e-06,
    'rotorDragCoefficient': 4.718e-05,
    'rollingMomentCoefficient': 1e-06,
}


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('--density', type=float, help='air density, kg/m^3')
    parser.add_argument('--temperature', type=float, help='air temperature, degrees C')
    parser.add_argument('--pressure', type=float, default=101325.0, help='air pressure, Pa')
    args = parser.parse_args()
    if (args.density is None) == (args.temperature is None):
        parser.error('give --density or --temperature')
    density = args.density
    if density is None:
        density = args.pressure / (287.05 * (args.temperature + 273.15))
    if not 0.8 < density < 1.4:
        parser.error(f'air density {density:.3f} kg/m^3 is not one a drone flies in')

    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'model.sdf')
    with open(path, encoding='utf-8') as file:
        model = file.read()
    for name, value in AT_STANDARD.items():
        model, count = re.subn(f'<{name}>[^<]*</{name}>',
                               f'<{name}>{value * density / STANDARD_DENSITY:.4g}</{name}>', model)
        if count != 4:
            raise SystemExit(f'model.sdf has {count} <{name}>, not 4; nothing was changed')
    with open(path, 'w', encoding='utf-8') as file:
        file.write(model)
    print(f'air density {density:.3f} kg/m^3: thrust is {100 * density / STANDARD_DENSITY:.1f}% '
          'of a standard day')


if __name__ == '__main__':
    main()
