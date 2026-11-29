# WWW workflow

This folder is the source of truth for editable web assets.

## Edit flow

1. Edit files in `www_work/` (for example: `bt.html`, `player.html`, `options.html`, `script.js`).
2. Run:

```bash
python www_work/gzip_to_data_www.py
```

3. The script compresses each eligible file to `data/www/` as a `.gz`
   file for runtime serving.

4. Upload filesystem to device (`Upload Filesystem Image` / uploadfs).

## Notes

- Do not edit runtime files in `data/www/` manually unless you really need an emergency hotfix.
- If you edit runtime directly, copy the change back to `www_work/` to keep sources consistent.

## Bluetooth output volume compensation

At the bottom of the Bluetooth output settings, set an offset from -20 to +6 dB
in 1 dB steps. Moving the slider applies and saves changes automatically, without
waiting for release. While a save is in flight, newer positions are combined into
the latest value and sent when the acknowledgement arrives. **Reset to 0 dB**
also applies and saves immediately. Zero dB preserves the original output.
The setting is shared by all BT output devices, not stored per pairing.

Failed saves are reported and the slider returns to the confirmed value.
After a disconnected session, the UI reloads the saved value rather than
replaying unconfirmed changes.

Compensation acts on the already volume-controlled BT PCM copy before conversion
to 16 bits. It leaves the local DAC and the main volume unchanged, and main volume
zero remains silent. Changes ramp over 30 ms of PCM (plus the existing relay
buffer latency). Positive offsets can clip loud recordings: saturation prevents
integer wraparound, but cannot prevent clipping distortion.

This requires both the updated firmware and regenerated/uploaded web assets.
Configuration version 10 migrates to version 11 with a 0 dB offset while retaining
the existing settings. Saved offsets are restored on reboot and WebUI reconnect.

The LVGL Bluetooth screen uses the same setting below the BT / BT + DAC / DAC
selector. Rotary focus runs through **+**, the three output choices, the volume
slider, then the paired devices. Press the encoder on the slider to enter editing;
rotation then adjusts the offset in 1 dB steps and saves it immediately. Press again
(or use Back) to leave editing and resume focus navigation. The knob changes color
and the footer shows the active control mode. Direct touch dragging also applies
and saves the offset, returning to navigation when released.
The caption is translated with `const_BtVolume`. The fill spans the track's full
inner width independently of the knob, so maximum compensation fills it to the
right border while the knob stays inside the rounded track.

Bluetooth input mode skips the output selector and volume slider in rotary
navigation. Changes from the WebUI are reflected on the LCD and vice versa.
The **+** icon has a larger touch target at the right of the header; only the left
half of the header returns to the menu.
