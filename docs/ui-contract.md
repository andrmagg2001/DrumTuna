# Interface contract

The interface (`ui/`) is a web page served by the plugin to a JUCE `WebBrowserComponent`. It talks to the plugin three ways.

## 1. State event (plugin to page)

Event `state`, about 30 times a second while the editor is open, built by `plugin/Source/StateMessage.cpp`. The editor starts sending only after the page has called `getState` (below), so nothing is sent to a page that is still loading.

```jsonc
{
  "v": 1,                      // format version
  "time": 12.345,              // seconds of audio analysed since the last prepare
  "level": -31.2,              // input peak, dBFS, falling 24 dB/s
  "floor": -62.0,              // estimated background noise, dBFS
  "clipping": false,           // a sample hit full scale during the last second
  "capturing": false,          // a strike is being recorded right now
  "strikes": 17,               // every strike detected, valid or not
  "dropped": 0,                // samples dropped because the analysis fell behind
  "last": {                    // the latest strike
    "valid": true, "pitch": { "hz": 147.21, "midi": 50, "cents": 4.4 },
    "confidence": 0.92, "level": -9.1, "clipped": false, "glide": true, "time": 12.01
  },
  "average": {                 // strike mode: the running average
    "count": 4, "capacity": 4, "pitch": { "hz": 147.2, "midi": 50, "cents": 4.3 },
    "spread": 0.9,             // standard deviation, cents
    "strikes": [147.1, 147.3, 147.2, 147.2]   // the strikes in the average, oldest first
  },
  "lugs": {                    // lug mode
    "count": 6, "current": 2, "perLug": 2,
    "mean": { "hz": 233.4, "midi": 58, "cents": 21.6 },
    "spread": 15.0,            // highest minus lowest lug, cents
    "items": [ { "measured": true, "hz": 233.8, "cents": 3.0, "strikes": 2, "spread": 0.4 } ]
  },
  "kit": [                     // Kick, Snare, Tom 1, Tom 2, Tom 3, Floor 1, Floor 2
    { "pitch": { "hz": 147.2, "midi": 50, "cents": 4.3 },
      "target": { "pitch": { "hz": 146.83, "midi": 50, "cents": 0 }, "offset": 4.3, "outOfRange": false } }
  ]
}
```

`pitch` is `null` (or missing) when there is nothing to show. `midi` and `cents` are the nearest note and the offset from it, measured from the reference A4 parameter. `offset` in a target is the measured pitch minus the target, in cents.

## 2. Parameters (both ways)

JUCE relays, read and written with `@juce-framework/webview`. IDs are stored in DAW projects and never change.

| ID | Relay | Values |
|---|---|---|
| `drum` | combo box | Kick, Snare, Rack tom, Floor tom |
| `mode` | combo box | Strike, Lugs |
| `lugCount` | slider | 3 to 16 |
| `strikesPerLug` | slider | 1 to 8 |
| `average` | slider | 1 to 16 strikes |
| `threshold` | slider | 6 to 36 dB above the noise floor |
| `input` | combo box | Left + Right, Left, Right |
| `slot` | combo box | Kick, Snare, Tom 1, Tom 2, Tom 3, Floor 1, Floor 2 |
| `reference` | combo box | Tom 1, Tom 2, Tom 3, Floor 1, Floor 2 |
| `scheme` | combo box | Fourths, Major thirds, Minor thirds, Major chord, Minor chord, Fifths |
| `snap` | toggle | targets on equal-tempered notes |
| `a4` | slider | 415 to 466 Hz |
| `notation` | combo box | C D E, Do Re Mi |

Selecting a drum on the kit map sets `slot` and the matching `drum` preset.

## 3. Native functions (page to plugin)

| Name | Arguments | Effect |
|---|---|---|
| `getState` | none | returns the current state; marks the page as ready for events |
| `resetAverage` | none | starts a new average |
| `selectLug` | lug index | moves to that lug; its next strike starts a fresh reading |
| `resetLugs` | none | clears the lug session |
| `clearSlot` | slot index | forgets one drum of the kit |
| `clearKit` | none | forgets the whole kit |

## Working in a browser

Outside the plugin the page runs on a simulated backend (`ui/src/mock.ts`) that produces synthetic strikes in the same format. `npm run dev` in `ui/`, then pick a situation from the menu in the corner, or open `?demo=strike`, `?demo=lugs`, `?demo=first`, `?demo=clip`, `?demo=quiet`.

To work on the page inside a running plugin, configure with `-DDRUMTUNA_UI_DEV_SERVER=ON`: the editor then loads `http://localhost:5173/` and reloads on every save.
