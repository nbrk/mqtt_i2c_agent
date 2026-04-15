This is a small example of using MQTT, OS-agnostic I2C-bus access and callout(9)-like postponed execution that implements a Linux/NetBSD program for repetitive query and distribution of sensor measurements.

The code was grabbed from a private repo during a project prototype phase and is not meant for the public; I've decided somebody might use it to quickly play with the idea.

Some of the project requirements was:
- C framework for OS-agnostic I2C sensors drivers in user-space
- dynamic loading/unloading of the drivers
- reporting via MQTT (libmosquitto)
- little or no external dependecies
- simplicity, minimal overhead
- platforms used: NetBSD/Linux
