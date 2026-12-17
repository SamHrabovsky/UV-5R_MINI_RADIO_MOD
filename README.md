# UV-5R Mini custom firmware

Free, open-source replacement firmware for the **Baofeng UV-5R Mini** (the 5 W model with the 1.44" colour
screen). It brings the apps and look of the [UV-5RM custom firmware](https://github.com/sophiel-meow/bf-5rh-firmware-open)
to the Mini, rewritten in C for the Mini's processor.

> **Read this first.** Flashing replaces the factory firmware and **there is no way back to stock**: no factory image
> for this radio is published. It has been run on **one** radio (firmware V0.05, hardware V1.7, model `NRFB`); see
> [Check your radio first](#check-your-radio-first). A failed flash can leave the radio unusable. You use this entirely at your own risk. You are responsible for
> transmitting only where you are licensed to.

## What you get

| | |
|---|---|
| **Radio** | VFO A/B and 1000 channels, direct frequency entry, receive CTCSS/DCS, transmit tone, repeater shift/offset, wide/narrow, HIGH/LOW power from the radio's own calibration, time-out timer |
| **Scan** | Hold `#`: scans the stored channels (or the VFO band). Stops on a signal and resumes after it ends |
| **Apps** (`MENU`) | **TEXT** (short messages between radios, with delivery confirmation; talks to the UV-5RM custom firmware and adjusts for the small frequency difference between radios), **SEARCH** (finds a nearby transmitter's frequency and tone), **SCANQT** (reads the tone on your frequency), **FOX HUNT** (signal meter and rough distance) |
| **Settings** (`MENU` → `SETTINGS`) | Current channel (incl. save the VFO as a named channel, delete a channel), all channels, audio (roger beep, squelch tail), display (screen time-out, key lock), programmable keys, TX band lock |
| **Battery** | Five bars with an adjustable full mark and the radio's original low-battery warnings |
| **Look** | Blue Angel theme, harp start-up chime, screen turns off after 10 s without a key (adjustable) |
| **PC** | `UV_Channels.html` reads and writes channels and bands in Chrome or Edge |

## Check your radio first

Both of these must match before you flash:

1. **Model:** hold `8` while switching the radio on. The screen must show `5MINI NRFB`.
2. **Firmware version:** in the factory menu, open **Radio Info**. It must show **Firmware V0.05** (Hardware V1.7).

| Factory firmware | Status |
|---|---|
| **V0.05** | **Confirmed** (the only version this has run on) |
| V0.04 | Not confirmed. It might be fine, but nobody has tried it yet |
| Anything else | Unknown. Don't flash |

Why the version matters: the update only rewrites the radio's program. The sounds and configuration data stay where
the factory firmware put them, and this image expects them where **V0.05** keeps them. V0.04 keeps the same data
48 bytes earlier. If the image and the radio disagree, the radio's own loader rejects the update at its final check,
and the radio can be left stuck in update mode with no way back. If your radio is on V0.04 and you try it anyway,
please report what happened so others know.

## What you need

- A UV-5R Mini that passed the checks above.
- The Baofeng programming cable (USB, CH340), pushed **all the way** into the radio's jack.
- A **fully charged** battery. The update takes about 4 minutes and the radio must not lose power. After the first
  install, the battery gauge at the top right shows the charge.
- Windows with [Python 3](https://www.python.org/) and pyserial: `py -m pip install pyserial`.
  (Other systems work too: use `python3` and your serial port name instead of `COM3`.)

Find the cable's COM port in Device Manager → Ports. The examples use `COM3`. Run every command from this folder.

## First install (from the factory firmware)

1. **Back up the radio (recommended).** This only reads: it saves your channels and the radio's calibration area.
   ```
   py tools\mini_read.py COM3 scan backup
   ```
2. **Put the radio in update mode.** Switch it off, hold **PTT-A** and the **`=`** side key, and switch it on. The
   screen shows the update screen.
3. **Flash.** The last argument is the image's SHA-256 (also in `firmware\SHA256SUMS.txt`). The tool refuses to send
   a file that doesn't match it.
   ```
   py tools\mini_fw_update.py COM3 flash firmware\mini-native-n45.ufw 80ef1c2fddf82f47c0902f0798149654a65726c496c9dba8c3d015107ed3050c
   ```
   You should see `image ok`, a `PONG`, then read counts scrolling for 3½–4 minutes, then
   `RESULT 0x00 in loader: OK`. **Don't touch the radio or the cable** until it says `Done`. The screen may go dark
   while it writes; that is normal.
4. The radio restarts by itself: the Blue Angel logo and chime, then the main screen.

## Updating to a newer build

No key combination is needed: the custom firmware listens for updates all the time.

1. Leave the radio on its main screen, with no app open and not transmitting. Check it answers:
   ```
   py tools\mini_native_diag.py COM3
   ```
   It should show `"build": ...`, `"rf_chip": "0x4829"` and `"tx_keyed": false`. Only flash when `tx_keyed` is false.
2. Flash the new image the same way as step 3 above. Your settings, channels and TEXT messages are kept.

To keep the startup photo and sounds from the personalized N44 image in this folder, use the following command for step 2. Replace `COM3` with the port used by your cable. Install only one N45 image.

```
py tools\mini_fw_update.py COM3 flash firmware\my-startup-n45.ufw 91759e6b79a5080894c24ac432c70a268d4fd96b98da0a4afa2ffa8f97fa9f99
```

The current build is **N45**. Check it under **Settings → System → Version**. A and B each remember their own group and channel after power-off. When upgrading from N42 or earlier, both sides start with the previously saved shared group. The radio receives 108.000–136.000 MHz in AM from the keypad and stored channels, including during scanning.

### Browsing all channels

From a named group on the main screen, tap **V/M**. The status bar shows **ALL** and the radio tunes **M001** or the first programmed slot. The arrows follow memory numbers across every group, including ungrouped channels. They skip empty slots and wrap at both ends. Tap **V/M** again to return to the group and channel you left. If that channel was deleted, the radio tries the first remaining channel in the group.

Use **A/B** at any time. Each side remembers its own place in ALL and its return channel, including after a restart. Choosing a different group with **[-]** replaces that side's previous group. If no group is selected, **V/M** starts at the first stored channel.

Hold **V/M** for 0.8 seconds on the main screen to tune frequencies manually. Tap **V/M** in frequency mode to return to stored channels.

### Adjusting the five-bar mark

**Settings → System → Battery** shows the measured voltage, refreshed every half second during receive. A missing reading shows `--`. **Full At** controls when the meter reaches five bars. With the calibration in this radio's backup, the default is **7.75 V** and the range is **7.30–8.40 V**.

If the meter needs adjustment, fully charge the battery, unplug the charger and let the voltage settle while receiving. Highlight **Full At**, press **MENU**, and use the arrows to select the closest 0.05 V step at or below the steady reading. Press **MENU** to save or **EXIT** to cancel. For example, a steady 7.57 V reading corresponds to 7.55 V. Allow a few seconds for the bars to settle. This changes the upper part of the gauge only. The measured voltage, charging behavior and factory low-battery warnings stay the same.

## Programming channels

Open `UV_Channels.html` in Chrome or Edge, connect the cable, and use **Read from radio** / **Write to radio**. It
can also load the built-in Clark County (Nevada) list as a starting point; change it to suit your area.

### Channel arrows and group information

On the radio, open **Settings → Keys → CH NEXT** and choose **UP** or **DOWN**. In stored-channel mode the chosen key moves to the next populated channel in the active group and wraps from last to first. The other key moves backward and wraps from first to last. Up is the default. This setting applies to manual channel changes on both A and B.

In the group picker, highlight a group and press **V/M** to read its information. Press **V/M** or **EXIT** to return to that row. Press **MENU** in the picker to tune the group.

In `UV_Channels.html`, use **Read my radio**, then **Edit** on a band to write its info screen. Each screen fits five lines of 20 printable characters. **Channel controls** sets the next-channel key and the information for **ALL**. Use **Write to radio** to apply the changes or **Save to file** to keep them in a CSV. The backup downloaded before a write also includes these settings on N44 and later.

## Startup photo and sounds

Open **Startup photo and sounds** in `UV_Channels.html`, then open `firmware/mini-native-n45.ufw` or a previously personalized image. Editing an N40 image keeps it on N40. Pick a slot, choose your file, and check the preview. Repeat for any other slots. **Restore selected default** restores the built-in asset for that slot.

- **Startup photo** fits the whole picture onto the 128 × 128 display and fills any empty space with black.
- **Local sounds** accept browser-readable audio, including WAV. The startup sound can last up to 4 seconds, each of the four keypad styles up to 0.4 seconds, and each TEXT notification up to 1 second. The editor converts the recording to 16 kHz mono.
- **Roger tones** can last up to 1 second. The radio's transmit tone generator plays one frequency at a time. Use a single-note melody or beep and listen to the converted preview before saving. Each of the four roger settings has its own slot.

Click **Save firmware**. In the same flash command shown above, use the downloaded file's path and the SHA-256 displayed beside it. Keep the personalized file if you want to edit it later. The original image for each build restores its built-in media. Channel programming and the radio's BEEP, ROGER, BOOT SCR and BOOT SND controls still work as before.

## Using the radio

| Key | Main screen |
|---|---|
| `0`–`9` | Type a frequency (VFO: 6 digits, MHz) or a channel number (3 digits) |
| `UP` / `DOWN` | Step the frequency, or the next/previous channel |
| `V/M` | Tap to switch between the group and ALL. Hold for manual frequency mode (VFO). |
| `A/B` | Switch sides and recall that side’s zone and channel |
| `[-]` | Pick a band (MODE); programmable |
| `MENU` | Apps and settings |
| `*` | Squelch level; hold = monitor (hold also unlocks the keys) |
| `#` | VFO: cycle the receive tone; **hold = scan** |
| Side `=` | HIGH/LOW power; hold = flashlight (both programmable) |
| PTT-B | Talk |
| PTT-A | Opens TEXT (programmable) |

In the settings lists: `MENU` edits an item, `UP`/`DOWN` change it, `MENU` keeps the change, `EXIT` puts the old value
back.

| Settings group | Items |
|---|---|
| CURRENT CHANNEL | W/N, PWR, RX TONE, TX TONE, SHIFT, OFFSET, BUSY LOCK, SCAN ADD, SAVE AS CH (VFO → a named channel), DELETE CH |
| ALL CHANNELS | SQL, MIC GAIN, STEP, TOT, TX INHIB, SCAN MD (time / carrier / stop), CH DISP (frequency / name / both) |
| AUDIO | BEEP, ROGER (roger / coin / Morse K / chirp), STE (squelch tail), RPT TAIL |
| DISPLAY | LIGHT (screen time-out), AUTO LOCK |
| KEYS | Side key click and hold, PTT-A, `[-]` click and hold, CH NEXT (UP/DOWN) |
| SYSTEM | TX LOCK (band presets), BOOT SCR, BOOT SND, BATTERY, FULL AT, FREQ ERR, RF CHIP, VERSION, RESET |

## Troubleshooting

| Problem | Fix |
|---|---|
| The tools get no answer | Push the cable fully in, charge the battery, unplug and replug the USB, then try again |
| TEXT messages often don't show DELIVERED | Check the battery gauge first: a nearly flat battery stops the radio from hearing the reply. Builds before N38 also missed many replies right after sending |
| `image sha256 ... does not match` | Wrong file or hash. Nothing was sent |
| The cable stops answering after transmitting | Transmitting with the cable plugged in can lock up the cable's USB chip. Unplug and replug it. Test transmit with the cable unplugged |
| The flash stopped part way | Run the same flash command again; the radio's loader waits for it |
| `SAVE OFF` on the main screen after starting | The memory area the firmware saves settings in already held other data, so it won't write there. The radio works, but settings changes aren't kept after switching off. Please report it |

## Building from source

The image is built from `fw/native` with JieLi's AC695N soundbox SDK 3.1.0 and their pi32v2 toolchain 2.4.6 (both
published by JieLi). `tools/cfg_minitest.py` and `tools/cfg_native.py` patch the SDK, `tools/build_sdk_ref.sh` builds
the ELF, and `tools/make_app_ufw.py` packages it. Packaging accepts the original N39 image as a known base, or the original V0.04-derived reference base.

## Credits and licence

- The apps, protocols and UI are ported from the UV-5RM custom firmware, built on
  [bf-5rh-firmware-open](https://github.com/sophiel-meow/bf-5rh-firmware-open).
- The update protocol follows Codeplug Studio's UV-5R Mini updater, as used by the
  [MM9PDY firmware](https://github.com/pskillen/mm9pdy-firmware) project.
- Licensed under the GNU GPL v3 (see `LICENSE`). Free to use, share and change; no warranty.
- The firmware image contains Baofeng's bootloader and stock resources, which are not covered by this licence.
