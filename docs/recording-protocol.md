# Recording protocol

How to record a drum so that DrumTuna's analysis can be checked against it and its presets tuned. A recording made this way is the most useful thing you can attach to a [Wrong reading](https://github.com/andrmagg2001/DrumTuna/issues/new?template=wrong_reading.yml) issue. Recordings you keep for yourself go in `recordings/`, which git ignores.

## Setup

- **Interface:** 48 kHz, 24-bit. No processing: no EQ, compression or "air". Set the gain so the peaks sit around −12 dBFS and never clip. Phantom power only for condenser mics.
- **Mic:** a dynamic mic if you have one, 3 to 5 cm above the head and 3 to 5 cm in from the rim, pointing at the head. Keep the same position for every take and note it.
- **Room:** no other sound. Start the first take with 10 s of silence, which measures the background noise.
- **Drum:** mute the other head (rest the drum on a towel, or a light hand on it), as when you tune one head at a time. Take the pillow out of the kick while you measure.
- **Strikes:** medium-soft and even, about 0.7 s apart. For the fundamental, strike in the centre. For the lugs, strike 3 to 5 cm in from the rim, in front of each lug.

## Takes

Any of these helps; the first is the most useful.

| Take | Drum | Head | Where | Strikes |
|---|---|---|---|---|
| T1 | a rack tom | batter | centre | 10 |
| T2 | the same tom | batter | each lug, clockwise (note which one is lug 1) | 5 per lug |
| T3 | the same tom | resonant | centre, then each lug | 10, then 5 per lug |
| T4 | kick | batter | centre | 10 |
| T5 | kick | batter | each lug | 5 per lug |
| T6 | the rack tom | batter | as T2, with one lug loosened by 1/8 of a turn (note which) | 5 per lug |
| T7 | the rack tom | both heads free | centre | 10 |
| T8 | the rack tom | batter | centre: soft, medium, hard | 5 at each force |

Name the files `YYYYMMDD_drum_head_position_take.wav`, for example `20261110_tom10_batter_lug3_t2.wav`, and write the drum sizes, the heads and anything you changed between takes in a short text file next to them.

## Analysis

```sh
build/release/tools/analyze_wav recordings/<file>.wav --drum tom --csv recordings/<file>.csv
build/release/tools/analyze_wav recordings/<file>.wav --drum tom --mode lugs --lugs 6 --strikes-per-lug 5
```

`--drum` takes `kick`, `snare`, `tom` or `floor`. For every strike it prints the frequency, note, cents, confidence, level and the strongest peaks of the spectrum, then the median and the spread. In lug mode it prints each lug's offset from the mean.

## Independent reference

On the same files, read the frequency of the main peak with the spectrum view of [Sonic Visualiser](https://www.sonicvisualiser.org/), or with a phone tuner while you record, and write the values down next to the recordings (`reference.csv`, one line per file). Without a reference, a reading can't be called right or wrong.
