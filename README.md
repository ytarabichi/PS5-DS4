# PS5-DS4

<p align="center">
  <a href="https://github.com/ytarabichi/PS5-DS4/releases/latest"><img src="https://img.shields.io/github/v/release/ytarabichi/PS5-DS4" alt="Latest release"></a>
  <a href="https://github.com/ytarabichi/PS5-DS4/actions/workflows/build.yml"><img src="https://github.com/ytarabichi/PS5-DS4/actions/workflows/build.yml/badge.svg" alt="Build"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/ytarabichi/PS5-DS4" alt="License: GPL-3.0"></a>
</p>

Use a **DualShock 4** (and Xbox One, Xbox 360 and Switch Pro controllers) on a jailbroken PS5. PS5-DS4 is an ELF payload that reads a USB controller and registers it with the PS5 as a **virtual DualSense**, so the whole system sees a normal DualSense: the home screen, the user picker, the PS button menu and PS5 games, with no game patching.

> **Based on [AnyController](https://github.com/BallerIsLeet/AnyController) by [BallerIsLeet](https://github.com/BallerIsLeet).** The virtual DualSense, USB transport, Switch Pro and Xbox 360 drivers, build system and release workflow come from that project. This fork adds DualShock 4 and Xbox One support and a few fixes; see [What this fork adds](#what-this-fork-adds).

## Supported controllers

| Controller | Connection | Status |
|---|---|---|
| Sony DualShock 4 (`054c:05c4`) | USB cable | Working |
| Sony DualShock 4 v2 (`054c:09cc`) | USB cable | Should work (same report format) |
| PowerA / ThrustMaster XB1 Classic Controller (`24c6:581a`) | USB cable | Working |
| Microsoft Xbox One / One S / Series controllers (`045e:02d1`, `02dd`, `02ea`, `0b12`) | USB cable | Untested |
| HORIPAD 4 / HORIPAD FPS Plus (`0f0d:008f`, `0f0d:0066`) | USB cable | Untested |
| Nintendo Switch Pro Controller (`057e:2009`) | USB cable | Working (from AnyController) |
| Xbox 360 / XInput controllers (`045e:028e`) | USB cable or 2.4GHz dongle | Working (from AnyController) |
| GameSir T4 Pro | 2.4GHz dongle (X-input mode) | Working (from AnyController) |

<p align="center">
  <img src="docs/photos/xb1-classic.jpg" width="300" alt="Wired PowerA XB1 Classic controller plugged into a PS5, Xbox button lit after the GIP power-on command">
  <br><sub>XB1 Classic controller on a PS5: the Xbox button lights up once the payload sends the power-on command.</sub>
</p>

Many third-party pads and dongles have an X-input mode that reports as an Xbox 360 controller, so they should work too.

Up to 4 controllers can be connected at once. Each one becomes its own DualSense, so local co-op works alongside a real DualSense.

<p align="center">
  <img src="docs/photos/player-select.jpg" width="100%" alt="PS5 game player select screen showing Player 1 and Player 2, both as DualSense controllers">
  <br><sub><b>Player 2 support confirmed:</b> a DualShock 4 and an XB1 Classic controller playing local co-op, both seen by a PS5 game as DualSense controllers.</sub>
</p>

Tested on PS5 firmware **13.60**.

## Requirements

- A jailbroken PS5 running an ELF loader that accepts payloads on port 9021, such as [elfldr](https://github.com/ps5-payload-dev/elfldr).
- The controller plugged into one of the PS5's USB ports (or its dongle, for wireless pads).

## Download

Get `ps5-ds4.elf` from the **[latest release](https://github.com/ytarabichi/PS5-DS4/releases/latest)**. No toolchain is needed. Each release also has a `SHA256SUMS` file to verify the download, and a `ps5-ds4.elf.json` for Payload Manager.

## Usage

1. Send the payload to the console with any payload sender, or with the script in this repo:
   ```bash
   python3 send_payload.py <PS5_IP> ps5-ds4.elf
   ```
   With Payload Manager, copy `ps5-ds4.elf` and `ps5-ds4.elf.json` into `/data/pldmgr/payloads/ps5-ds4/` and launch it from there.
2. A notification says "PS5-DS4 v1.0.0 running". Plug in the controller. You'll get a "connected as DualSense" notification and the user picker, the same as with a real DualSense.

Sending the payload again replaces the copy that's already running.

## DualShock 4: PS button opens "select user"

If pressing **PS** on a DS4 takes you to the home screen and then a "select user" prompt, the PS5 is connecting to the DS4 over **Bluetooth** at the same time as the payload reads it over USB. A DS4 that has been paired with the console wakes its Bluetooth radio when PS is pressed.

To avoid the conflict, use either of these PS5 settings:

- **Settings → Accessories → General → Bluetooth Accessories:** delete the DS4 from the list.
- **Settings → Accessories → Controllers → Communication Method:** set it to **Use USB Cable**.

Then send the payload, and plug the DS4 in after the "running" notification.

## DualShock 4 light bar

Hold **R1 + R2** (R2 at least halfway), then use the D-pad:

| D-pad | Light bar |
|---|---|
| Right / Left | Next / previous colour: blue, red, green, pink, purple, orange, cyan, white, off |
| Up / Down | Brighter / dimmer (4 levels) |

<p align="center">
  <img src="docs/photos/ds4-lightbar.jpg" width="300" alt="DualShock 4 plugged into a PS5 by USB, light bar set to cyan with the R1 + R2 + D-pad shortcut">
  <br><sub>Light bar set to cyan with R1 + R2 + D-pad.</sub>
</p>

Each controller starts in its PlayStation player colour (blue, red, green, pink) and keeps its colour through a brief USB drop. The buttons still reach the game, so avoid the combo mid-game if it matters. The colour resets when the payload restarts.

## Button mapping

Buttons are mapped **by position**, so the bottom face button is always Cross:

| PS5 | DualShock 4 | Switch Pro | Xbox 360 / Xbox One |
|---|---|---|---|
| Cross ✕ | Cross | B | A |
| Circle ○ | Circle | A | B |
| Square □ | Square | Y | X |
| Triangle △ | Triangle | X | Y |
| L1 / R1 | L1 / R1 | L / R | LB / RB |
| L2 / R2 | L2 / R2 (analog) | ZL / ZR (digital) | LT / RT (analog) |
| L3 / R3 | L3 / R3 | Stick clicks | Stick clicks |
| Options | Options | + | Start / Menu |
| Create | Share | − | Back / View |
| Touchpad click | Touchpad click | Capture | — |
| PS button | PS | Home | Guide |

## What this fork adds

- **DualShock 4 driver** ([`src/controllers/ds4.c`](src/controllers/ds4.c)): maps the DS4's 64-byte USB input report (sticks, analog triggers, hat-switch D-pad, Share, PS, touchpad click) to the virtual DualSense, and drives the light bar through the DS4 output report.
- **Xbox One (GIP) driver** ([`src/controllers/xboxone.c`](src/controllers/xboxone.c)): Xbox One pads stay dark and silent until the host sends a GIP "power on" command. The driver powers the pad on, lights the Xbox button, acknowledges packets that request it (the Guide button is resent until acknowledged), and maps GIP input packets.
- **Create button bit found:** the upstream bit (`0x00200000`) acted as the DualSense mic-mute button on hardware. Create is `0x00000001`, verified with a DS4.
- **Light bar shortcut:** R1 + R2 + D-pad, kept per controller slot.
- **PS button conflict traced to Bluetooth:** with a DS4 plugged in, PS sent the console to the home screen and a "select user" prompt. The kernel log showed our virtual pad receiving PS correctly, then the system adding a *second* DUALSHOCK4 device at the same moment while the DS4's USB reports paused. Detaching every USB interface driver made no difference, which pointed away from USB: a DS4 that is paired with the console wakes its Bluetooth radio when PS is pressed. Removing the pairing, or setting the PS5 to use the USB cable, fixes it.
- **D-pad bug fixed during development:** the DS4 hat switch reports 0 for up and 8 for released; treating 0 as "released" lost up, and treating 8 as a direction left down stuck on.

## Building

Requires the PS5 payload SDK from **[ps5-payload-dev/sdk](https://github.com/ps5-payload-dev/sdk)**, v0.45 or newer. Its README covers installation (clang-18 and lld-18 on Linux or WSL).

> The older `john-tornblom/ps5-payload-sdk` repository stopped being updated in 2024. Payloads built with it crash in their startup code under current ELF loaders.

```bash
export PS5_PAYLOAD_SDK=/path/to/installed/sdk
make
make send PS5_HOST=<PS5_IP>
```

On Windows, `build_ps5.sh` runs the same build from WSL.

### Releasing

Every push to `main` is built by the [Build workflow](.github/workflows/build.yml), and the ELF is attached to the run as an artifact. To publish a release, bump the version in [`include/anycontroller.h`](include/anycontroller.h), commit, then push a matching tag:

```bash
git tag v1.0.0
git push origin v1.0.0
```

The [Release workflow](.github/workflows/release.yml) builds the payload and publishes a GitHub release with the ELF, checksums and Payload Manager metadata. It refuses to publish if the tag doesn't match the version in the header.

## How it works

<p align="center">
  <img src="docs/how-it-works.svg" width="100%" alt="Controller, then USB access through ugen, then a driver, then the /dev/hid virtual pad, then the PS5 sees a DualSense">
</p>

- **Virtual DualSense:** `/dev/hid` accepts three ioctls (add device, insert input, delete device) that libScePad uses for virtual pads, and it doesn't check who is calling. A payload can register a pad the kernel treats as a real DualSense. Interface discovered by [FGG-XSense](https://github.com/FGGstore/FGG-XSense). See [`src/vpad.c`](src/vpad.c).
- **USB access:** the PS5 has no `uhid` device. Controllers appear only as FreeBSD `ugen` nodes (`/dev/usb/B.A.E`). The payload identifies devices by their USB descriptor, detaches Sony's HID driver, claims the interface and reads reports from the interrupt endpoints. See [`src/transport/usb.c`](src/transport/usb.c).
- **Switch Pro Controller:** over USB it drops off the bus every second or so until the host sends the USB handshake and the "no timeout" command. The driver sends the same sequence as Linux's `hid-nintendo`, then enables full 0x30 reports and the motion sensor. See [`src/controllers/switch_pro.c`](src/controllers/switch_pro.c).
- **Xbox 360 / XInput:** standard 20-byte input reports. The driver sends the player-LED command on connect, which also makes multi-mode dongles stay in X-input mode instead of cycling. See [`src/controllers/xbox360.c`](src/controllers/xbox360.c).
- **DualShock 4:** no handshake is needed; the pad streams input reports as soon as its endpoint is open. See [`src/controllers/ds4.c`](src/controllers/ds4.c).
- **Xbox One:** GIP protocol, powered on by the host. See [`src/controllers/xboxone.c`](src/controllers/xboxone.c).
- **Brief drops:** if a controller drops off USB, its virtual DualSense is kept for 3 seconds. A quick reconnect then resumes on the same pad, without a disconnect or user re-pick.

### Adding a controller

Each controller type is a `ControllerDriver` (see [`include/controller.h`](include/controller.h)): a VID/PID, an optional `setup` step for handshakes, and a `parse_input` that turns raw reports into a `NormalizedInput`. Register it in [`src/controller.c`](src/controller.c).

## Debugging

The payload logs to the kernel log, with lines prefixed `[AnyController]`. With a klog server running on the console (port 3232), you'll see attach and detach events, per-5-second report counts and any errors:

```
[AnyController] usb 2.2: opened Switch Pro Controller (057e:2009)
[AnyController] slot 0: Switch Pro Controller -> vpad handle=14877453
[AnyController] slot 0: 751 reports/5s, 0 submit failures
```

## Not yet supported

- Bluetooth controllers
- Rumble from games, and light bar control from games
- Motion controls (gyro)
- DS4 touchpad movement (only the click is passed through)
- Generic HID gamepads

## Credits

- [AnyController](https://github.com/BallerIsLeet/AnyController) by [BallerIsLeet](https://github.com/BallerIsLeet): the project this fork is built on
- [FGG-XSense](https://github.com/FGGstore/FGG-XSense): discovery of the `/dev/hid` virtual pad interface
- [ps5-payload-dev](https://github.com/ps5-payload-dev): the payload SDK, ELF loader and klog server
- [dekuNukem/Nintendo_Switch_Reverse_Engineering](https://github.com/dekuNukem/Nintendo_Switch_Reverse_Engineering): Switch controller protocol
- Linux `hid-nintendo`, `xpad` and `hid-playstation` drivers: reference handshake sequences, the Xbox One GIP protocol and the DS4 report layout
- [MissionControl](https://github.com/ndeadly/MissionControl) and [PoorDS4](https://github.com/ItsBlurf/PoorDS4): inspiration

## License

GPL-3.0. See [LICENSE](LICENSE).

Not affiliated with Sony, Nintendo or Microsoft.
