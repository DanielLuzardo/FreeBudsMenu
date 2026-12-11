<img src="assets/rotation.gif" width="480" alt="FreeBuds SE 2 earbuds and charging case">

# FreeBuds Menu

A lightweight macOS menu bar app for HUAWEI FreeBuds SE 2. Click the earbuds icon to check the left earbud, right earbud and charging case separately. The app runs without a Dock icon.

## Build and run

Install the Xcode Command Line Tools, then run these commands from the repository root.

```sh
sh build.sh
open FreeBuds.app
```

The build script renders a 60-frame turntable from the original 3D geometry in `Render.cpp`, then compiles the Objective-C app, signs it locally and runs Bluetooth packet tests. Close any other copy before launching. The tests cover message parsing and command encoding. They do not test a live Bluetooth connection.

The menu plays one two-second rotation when opened. With Reduce Motion enabled, it shows a still frame. The models are approximations drawn from the product shape. No 3D rendering runs in the app.

## Connect your earbuds

Pair your FreeBuds with your Mac and allow Bluetooth access when prompted. Keep “FreeBuds SE 2” in the Bluetooth device name so the app can find them.

The case shows its last reported charge. To refresh it, leave one earbud in the case with the lid open. A dash means the reading is missing or zero. Closing the lid can cause an earbud to report zero even when it still has power.

## Controls

- **Sound** offers Default, Bass Boost, Treble Boost and Voice Boost.
- **Low Latency** lets you toggle low-latency mode.
- **Gestures** lets you assign double and triple taps separately for each earbud and configure double taps for calls.

Controls become available when the earbuds report their settings. After a change, the app reads the setting again and marks the value returned by the earbuds. No preset is applied automatically. Long presses are omitted because support is unverified on this model.

## References and artwork

The Bluetooth implementation uses RFCOMM channel 1. See the [SE 2 protocol captures](https://github.com/ncr/omarchy-headphones/blob/main/PROTOCOL.md), the [OpenFreebuds SE 2 profile](https://github.com/melianmiko/OpenFreebuds/blob/main/openfreebuds/driver/huawei/driver/per_model/buds_se_2.py) and its [command handlers](https://github.com/melianmiko/OpenFreebuds/tree/main/openfreebuds/driver/huawei/handler).

The [earbuds illustration](assets/freebuds-se-2.svg) was drawn for this independent project. The menu bar uses an Apple system symbol. See [Huawei’s FreeBuds SE 2 product gallery](https://consumer.huawei.com/en/headphones/freebuds-se-2/) for official photos and colour options. This project is unaffiliated with Huawei.
