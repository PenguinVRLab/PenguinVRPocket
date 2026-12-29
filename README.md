# PenguinVRPocket

**VR in your pocket.** PenguinVRPocket turns an ordinary Android phone into a VR headset. Put the phone in a
Cardboard-style viewer, and it shows the VR games that run on your Linux PC, streamed over Wi-Fi.

> **Early days.** The source code is here; an app to download is not yet. For now you build it yourself:
> [`docs/building.md`](docs/building.md) for the app, and [`patches/monado-android`](patches/monado-android/README.md) for the
> phone's OpenXR runtime.

## What it does

- Shows the game in 3D, one picture for each eye, through the lenses of a Cardboard-style viewer.
- Follows your head as you turn and tilt it.
- Works with a Bluetooth gamepad: pair it with the phone, and it plays the game on your PC. The gamepad rumbles when
  the game asks for it.
- Works with a small Bluetooth VR remote in the app's own menus.
- Connects again by itself when the Wi-Fi drops out.
- Streams from the normal WiVRn server on your PC.

The games run on the PC. The phone is the headset, not the console.

## What it does not do

- It does not follow you when you lean or walk: a phone's motion sensors only tell which way it is turned.
- It has no hand tracking and no VR controllers.
- The view can slowly drift to one side during a long session. We are working on it.

## What you will need

- An Android phone with a gyroscope, on Android 10 or newer. We test on a Motorola Edge+ (2023) with Android 16.
- A Cardboard-style viewer that fits the phone.
- A Bluetooth gamepad for playing. We use a PlayStation 5 one.
- On the phone, beside the app: Monado's Android runtime with our patches
  ([`patches/monado-android`](patches/monado-android/README.md)), and Khronos's "OpenXR Runtime Broker" from Google Play,
  with Monado chosen in it.
- A Linux PC with [WiVRn](https://github.com/WiVRn/WiVRn) 26.11, on the same network. The app and the server have to be the
  same version.

There is no iPhone version.

## Talk to us

Questions, ideas, or a phone you would like to see working: [our Discord](https://discord.gg/qZQw6GRY8j).

## Licence and thanks

PenguinVRPocket is a fork of **[WiVRn](https://github.com/WiVRn/WiVRn)**, which does the streaming, and it uses
**[Monado](https://monado.freedesktop.org)** for the phone's sensors and lenses. Most of this software is their work. Thank you.
This is a separate project: please bring problems with PenguinVRPocket to us, not to them.

The first commit of this repository is WiVRn 26.11, unchanged. Everything after it is ours.

The source code is under the GNU General Public License, version 3: see [`COPYING`](COPYING). The source file we add to
Monado, in [`patches/monado-android`](patches/monado-android/README.md), is under the Boost Software License 1.0, like
Monado itself. Our pictures (the icon and the default room) are under CC BY-NC 4.0: see
[`LICENSE-PENGUINVR-ART.md`](LICENSE-PENGUINVR-ART.md).
