<h1 align="center">FreeBuds Menu</h1>
<p align="center">
  Check both earbuds and the charging case from your Mac’s menu bar.<br>
  <strong>HUAWEI FreeBuds SE 2</strong> · Native macOS app · Bluetooth
</p>

<p align="center">
  <a href="#quick-start">Quick start</a> ·
  <a href="#controls">Controls</a> ·
  <a href="#troubleshooting">Troubleshooting</a> ·
  <a href="#how-it-works">How it works</a>
</p>

<p align="center">
  <img src="assets/panel-light.png" width="316" alt="Light mode battery panel showing 97% left, 97% right and 23% case">
  &nbsp;
  <img src="assets/panel-dark.png" width="316" alt="Dark mode battery panel showing 76% left, 72% right and 18% case">
</p>
<p align="center"><sub>Light and dark previews rendered with the app’s native panel and sample readings.</sub></p>

Click the earbuds icon to see three separate battery levels, switch sound presets or change what a tap does. Close the menu and only the icon remains. FreeBuds Menu stays out of the Dock.

## Quick start

You’ll need an Intel or Apple Silicon Mac running macOS Ventura 13 or later with Bluetooth, a pair of **FreeBuds SE 2** and the Xcode Command Line Tools. If you need the tools, run `xcode-select --install` and finish the installer first.

```sh
git clone https://github.com/DanielLuzardo/FreeBudsMenu.git
cd FreeBudsMenu
sh build.sh
open FreeBuds.app
```

1. Connect the earbuds in **System Settings → Bluetooth**.
2. Allow Bluetooth access when FreeBuds Menu asks.
3. Click the **earbuds icon** in the menu bar.

Keep one copy of `FreeBuds.app` in a permanent location such as Applications. Choose **Launch at Login** in the menu to start it automatically. A checkmark means it is enabled. Choose it again to turn it off. If macOS requests approval, allow FreeBuds in Login Items.

## Controls

| Menu item | What you can do |
| --- | --- |
| **Sound** | Choose Default, Bass Boost, Treble Boost or Voice Boost. |
| **Low Latency** | Turn low-latency mode on or off. |
| **Gestures** | Assign double and triple taps separately for each earbud. Set how double taps handle calls. |
| **Refresh** | Request a fresh battery reading. |

Controls become available as the earbuds report their settings. After a change, the app reads the setting again and checks the value the earbuds return. It never applies a preset automatically.

## Troubleshooting

**Why hasn’t the case percentage changed?**<br>
The earbuds relay the last charge reported by the case. Leave one earbud inside with the lid open, then click **Refresh**.

**What does a dash mean?**<br>
A reading is missing or the device reported zero. Closing the lid can cause an earbud to report zero even when it still has power.

**Why can’t the app find my earbuds?**<br>
Check that they’re connected to this Mac, that Bluetooth access is allowed and that their Bluetooth name contains “FreeBuds SE 2”.

## How it works

<p align="center">
  <img src="assets/rotation.gif" width="432" alt="Two upright earbuds and an open charging case rotating independently">
  <br><sub>The preview loops. The app plays one two-second rotation each time the menu opens.</sub>
</p>

[Render.cpp](Render.cpp) generates 60 frames from custom 3D models at build time. The app plays them on demand and shows a still frame when **Reduce Motion** is enabled.

The [build script](build.sh) compiles the Objective-C app, signs it locally and runs tests for packet parsing and command encoding. Testing the Bluetooth connection and device settings requires physical earbuds. Long-press controls are omitted because support is unverified for this model.

<details>
<summary>Protocol references and artwork</summary>

The app communicates directly over Bluetooth RFCOMM channel 1. The implementation draws on [SE 2 protocol captures](https://github.com/ncr/omarchy-headphones/blob/main/PROTOCOL.md), the [OpenFreebuds SE 2 profile](https://github.com/melianmiko/OpenFreebuds/blob/main/openfreebuds/driver/huawei/driver/per_model/buds_se_2.py) and its [command handlers](https://github.com/melianmiko/OpenFreebuds/tree/main/openfreebuds/driver/huawei/handler).

The [vector illustration](assets/freebuds-se-2.svg) and 3D models were made for this project. The menu bar uses an Apple system symbol. Visit [Huawei’s product gallery](https://consumer.huawei.com/en/headphones/freebuds-se-2/) for official photos.

</details>

---

<sub>FreeBuds Menu is an independent project unaffiliated with Huawei.</sub>
