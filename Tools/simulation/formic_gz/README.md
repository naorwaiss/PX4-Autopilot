# Formic Gazebo models and worlds

These files are not in the `gz` submodule, because that is PX4's public model repository. The PX4 build
links them into `Tools/simulation/gz`, where PX4 and Gazebo look for them.

| Name | What it is |
|---|---|
| `models/apex7` | APEX HD 7 camera drone: four side cameras, one down camera, FPV camera |
| `worlds/apex7_yard.sdf` | Yard with objects around the drone, for low flights |
| `worlds/apex7_field.sdf` | 500 m field with buildings, for high flights |

## Fly

    make px4_sitl gz_apex7                # default world
    make px4_sitl gz_apex7_apex7_yard     # the yard

The field needs its ground picture first. It is not in git because it is 29 MB (needs numpy and Pillow):

    python3 Tools/simulation/formic_gz/models/apex7_field/make_field.py
    make px4_sitl gz_apex7_apex7_field

## Air density

Gazebo's motor model has no air density. This script changes the motor values in `model.sdf` for
another temperature. Run it before the simulator starts:

    python3 Tools/simulation/formic_gz/models/apex7/set_air_density.py --temperature 35
