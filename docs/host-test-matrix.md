# Host test matrix

Hands-on checks of DrumTuna in real hosts, version 0.1.0. Fill in one row per host and format; note the host version and the date.
Status: **pass**, **fail** (open an issue and link it), or **n/a**.

## Automated checks (done)

| Check | Tool | Result |
|---|---|---|
| VST3, Debug and Release | pluginval 1.0.4, `--strictness-level 10` | pass, 0 assertions |
| AU, Debug and Release | pluginval 1.0.4, `--strictness-level 10` | pass, 0 assertions |
| AU | `auval -v aufx Dtun Dtna` | pass |
| Processor | `DrumTunaPluginTests` (bus layouts, bit-exact pass-through, 44.1 to 192 kHz, input choice, state) | pass |
| Editor in WebKit | `DrumTuna Editor Check.app` | pass |

## Hosts

| Host and version | Format | Loads | Reads a strike | Save and reopen | Bounce | Null test | Notes |
|---|---|---|---|---|---|---|---|
| Logic Pro | AU | | | | | | |
| GarageBand | AU | | | | | | |
| Reaper | VST3 | | | | | | |
| Reaper | AU | | | | | | |
| Ableton Live | VST3 | | | | | | |
| Ableton Live | AU | | | | | | |
| Studio One | VST3 | | | | | | |
| Bitwig Studio | VST3 | | | | | | |
| Cubase | VST3 | | | | | | |
| FL Studio | VST3 | | | | | | |
| DrumTuna app | Standalone | | | n/a | n/a | n/a | |

## What to check in each host

1. **Loads:** the host finds the plugin after a rescan; the editor opens at its default size and resizes from 640 × 420 to 1920 × 1200 without blank areas.
2. **Reads a strike:** with the input monitored, a tom strike shows a note within a second; the input meter moves; "No input" appears when the input is silent.
3. **Tracks:** a mono track, a stereo track, and a mono track into a stereo bus. On a stereo track, **Input** set to Left, then Right, follows the right channel.
4. **Sample rates and buffers:** 44.1, 48, 88.2 and 96 kHz; buffers of 32, 128, 512 and 2048 samples. Change the sample rate while the project plays: no crash, and readings carry on.
5. **Save and reopen:** set every setting away from its default, measure two drums in the kit and a few lugs, save, quit, reopen. Settings and the kit come back.
6. **Bounce:** an offline bounce of a track with DrumTuna on it finishes, and the audio is identical to a bounce without it (null test below).
7. **Instances:** five or more instances on different tracks, editors open: CPU stays low and nothing stutters.
8. **Editor:** open and close the editor 50 times; bypass the plugin; stop and start the transport; remove the plugin while a strike is being analysed. No crash, no hang.

## Null test

1. Bounce a drum track without DrumTuna.
2. Bounce it again with DrumTuna on it, with the same settings otherwise.
3. Put both bounces on two tracks, invert the polarity of one, and play them together. The result must be digital silence (the meter shows nothing at all).

## Results

| Date | Host and version | Format | Problem | Issue |
|---|---|---|---|---|
| | | | | |
