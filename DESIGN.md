---
name: DrumTuna
description: A drum tuner that reads like a tracking session, labelled on masking tape and marked in grease pencil.
colors:
  ground: "#161719"
  panel: "#1b1c1f"
  seam: "#2c2d31"
  raise: "#24252a"
  scale-zone: "#25262a"
  ink: "#efe8d7"
  ink-2: "#aaa391"
  ink-3: "#6f6a5f"
  tape: "#e6dbbf"
  tape-faded: "#8d8572"
  marker: "#1d1b18"
  grease: "#e5482f"
  grease-text: "#ff6b4f"
  ballpoint: "#86a0ff"
typography:
  note:
    fontFamily: "Archivo, -apple-system, system-ui, sans-serif"
    fontSize: "clamp(4.5rem, min(31vh, 16vw), 24rem)"
    fontWeight: 830
    lineHeight: 0.8
    letterSpacing: "-0.035em"
  cents:
    fontFamily: "Archivo, -apple-system, system-ui, sans-serif"
    fontSize: "clamp(2rem, min(11vh, 5.6vw), 8rem)"
    fontWeight: 680
    lineHeight: 1
    letterSpacing: "-0.02em"
  verdict:
    fontFamily: "Archivo, -apple-system, system-ui, sans-serif"
    fontSize: "1.143rem"
    fontWeight: 650
    lineHeight: 1.35
  body:
    fontFamily: "Archivo, -apple-system, system-ui, sans-serif"
    fontSize: "1rem"
    fontWeight: 450
    lineHeight: 1.35
  caps:
    fontFamily: "Archivo, -apple-system, system-ui, sans-serif"
    fontSize: "0.786rem"
    fontWeight: 700
    lineHeight: 1.35
    letterSpacing: "0.08em"
  tape:
    fontFamily: "Archivo, -apple-system, system-ui, sans-serif"
    fontSize: "0.857rem"
    fontWeight: 760
    lineHeight: 1
    letterSpacing: "0.05em"
  control:
    fontFamily: "Archivo, -apple-system, system-ui, sans-serif"
    fontSize: "0.857rem"
    fontWeight: 600
    lineHeight: 1.35
rounded:
  control: "5px"
  group: "7px"
  drum: "50%"
spacing:
  xs: "0.4rem"
  sm: "0.75rem"
  md: "1.1rem"
  lg: "1.6rem"
components:
  segmented-option:
    textColor: "{colors.ink-2}"
    typography: "{typography.control}"
    rounded: "{rounded.control}"
    height: "2rem"
    padding: "0 0.9rem"
  segmented-option-selected:
    backgroundColor: "{colors.tape}"
    textColor: "{colors.marker}"
  button:
    textColor: "{colors.ink-2}"
    typography: "{typography.control}"
    rounded: "{rounded.control}"
    height: "2.1rem"
    padding: "0 0.75rem 0 0.6rem"
  button-hover:
    backgroundColor: "{colors.raise}"
    textColor: "{colors.ink}"
  button-primary:
    backgroundColor: "{colors.tape}"
    textColor: "{colors.marker}"
    rounded: "{rounded.control}"
    height: "2.1rem"
  button-confirm:
    textColor: "{colors.grease-text}"
  tape-label:
    backgroundColor: "{colors.tape}"
    textColor: "{colors.marker}"
    typography: "{typography.tape}"
    padding: "0.38em 0.8em 0.32em"
  select:
    backgroundColor: "{colors.ground}"
    textColor: "{colors.ink}"
    rounded: "{rounded.control}"
    height: "1.95rem"
---

# Design System: DrumTuna

## Overview

**Creative North Star: "The tracking session"**

DrumTuna treats a kit like a session being tracked: every drum is a channel, labelled on a strip of masking tape in marker, and whatever is being worked on gets circled in red grease pencil, the way an engineer marks a console or a track sheet. Targets are written in blue ballpoint. The ground is console charcoal, split by one-pixel seams and never lifted by shadows.

It is a working screen read from the drum stool, one to two metres away, often in a dim room. Hierarchy comes from scale alone: the note is enormous, the cents are large, everything else is small. Only the needle moves continuously; every other change steps.

**Key Characteristics:**
- Masking-tape labels: flat cream strips, cut straight, laid on at a slight tilt.
- Red grease pencil marks the drum or lug being worked and underlines whatever is off.
- Blue ballpoint for targets and the reference tom.
- One family, Archivo, from wide and heavy (the note) to condensed caps (labels and tape).
- Every dot, tick and needle position sits at its exact measured value.

## Colors

Restrained, with every colour doing one job on charcoal.

### Primary
- **Masking tape** (#e6dbbf): labels, the selected option of a segmented control, the primary button, the zero of the scale. Unmeasured drums wear faded tape (#8d8572).
- **Marker** (#1d1b18): text written on tape.

### Secondary
- **Grease pencil** (#e5482f): the loop around the armed drum or current lug, underlines under what is off, the clipping meter. Its text tint (#ff6b4f) carries warnings and readable red text.

### Tertiary
- **Ballpoint** (#86a0ff): tom targets and the underline of the reference tom.

### Neutral
- **Ground** (#161719): the reading side. **Panel** (#1b1c1f): bar and side panel. **Seam** (#2c2d31): one-pixel dividers, borders, tracks. **Raise** (#24252a): hover.
- **Ink** (#efe8d7) for readings, **Ink 2** (#aaa391) for secondary text and labels, **Ink 3** (#6f6a5f) for ticks and empty drums only, never for text that must be read.

### Named Rules

**The Grease Pencil Rule.** Red marks only two things: what is being worked on, and what is off. Never decoration, never a brand accent.

**The Ballpoint Rule.** Blue means a plan, not a measurement: targets and the reference tom only.

**The Never-Only-Colour Rule.** Every deviation also has a sign, an arrow or a word (Sharp, Flat, Tighten, Loosen). Red never stands alone.

## Typography

**Font:** Archivo, variable in width (62-125%) and weight, self-hosted, OFL. Tabular lining figures everywhere.

**Character:** a workhorse grotesque that goes wide and heavy for the reading and condensed for labels, like a console's printed legends.

### Hierarchy
- **Note** (830, stretch 115%, up to 24rem, line-height 0.8): the note name; the octave sits beside it at 0.36em in Ink 2.
- **Cents** (680, up to 8rem): the signed offset, with "cents" as a small unit.
- **Verdict** (650, 1.143rem, stretch 88%): In tune, Sharp, Flat, Tighten, Loosen.
- **Body** (450, 1rem, base 14px; 16px from 1200x760, 18px from 1600x1000).
- **Caps** (700, 0.786rem, stretch 75%, tracking 0.08em, uppercase): status and panel names.
- **Tape** (760, stretch 75%, tracking 0.05em, uppercase): text on tape.

### Named Rules

**The Scale Contrast Rule.** Hierarchy comes from size alone. No boxes, cards or rules around the reading.

## Layout

Bar on top (armed drum on tape, Strike/Lugs switch, input meter, settings). Below it, the reading on the left (about 59%) and a side panel on the right: the kit map, the lug ring or the settings. Panels are split by one-pixel seams. The kit map and the lug ring are squares sized from the space available, so drums and heads stay round.

The window runs from 640x420 to 1920x1200. Narrower than 760 px the side panel shrinks and the wordmark hides. Under 470 px of height the vertical rhythm tightens. A kit map under 300 px keeps only each target's arrow and cents. A lug scale under 560 px labels every 10 cents instead of every 5, and lug numbers that sit together share one label.

## Elevation & Depth

Flat. Depth is one step of tone (Ground, Panel, Raise) and one-pixel seams.

### Named Rules

**The Seam Rule.** Divide with a one-pixel seam, never with a shadow.

## Shapes

Controls have 5 px corners and segmented groups 7 px. Drums, heads and the pencil loop are circles. Tape is a rectangle cut straight and rotated by about one degree.

## Components

### Buttons
- **Default:** transparent, seam border, Ink 2 text, icon and label; Raise and Ink on hover.
- **Primary:** tape background with marker text (Done).
- **Destructive:** two clicks. The first turns it grease red and asks ("Clear 4 drums?") for 3 seconds; the second acts.

### Segmented controls
A ground-coloured track with a seam border. The selected option is a piece of tape.

### Inputs
Native selects and range sliders, themed: ground fill, seam border, a tape-coloured slider thumb. Steppers are a minus, a value and a plus.

### Navigation
The Strike/Lugs segmented control in the bar; the settings button swaps the side panel for settings, inline, with no modal.

### The demo bar (browser only)
In a browser, outside the plugin, a 3rem strip along the bottom on the panel fill with a seam on top: "Live demo" in caps, a one-line note that the strikes are simulated (it truncates before anything else does), the situation select and a tape "Get DrumTuna" button leading to the project. The app above it gives up the same height. On a phone held upright the page is laid out at 640px, the plugin's minimum width, and scaled to fit. Inside the plugin none of this exists.

### The kit map (signature)
The kit seen from above, drummer at the bottom: kick, snare, three toms, two floors as circles sized like the drums. Each drum wears tape with its name, shows its note and cents inside, and its target below in ballpoint. Unmeasured drums are dashed. The armed drum is circled in grease pencil. Clicking a drum arms it.

### The lug ring (signature)
The head from above with a tape tab at every lug, lug 1 at twelve o'clock and then clockwise. Each tab shows its offset from the mean; lugs off by more than 3 cents get an arrow and a grease-pencil underline. The current lug is circled. The centre reads the spread ("15 cents spread") and a verdict.

### The cents scale (signature)
A printed ruler of ±50 cents (±25 around the mean in lug mode), the zero on a tab of tape, a faint in-tune zone of ±3 cents, one dot per strike at its exact offset and a hairline needle that follows the average.

## Do's and Don'ts

### Do:
- **Do** put a label on tape when it names a drum, a lug or the current choice.
- **Do** use grease red for the item being worked and for what is off, and say it in words too.
- **Do** keep every mark on a scale at its measured value.
- **Do** step state changes (90 ms, two frames); only the needle moves continuously, and it stops moving with reduced motion.
- **Do** show a reading dimmed and say why when it cannot be trusted (clipped, unsure, no input).

### Don't:
- **Don't** add shadows, cards or boxes around the reading.
- **Don't** use red or green alone to mean in tune or out of tune.
- **Don't** fake material: no torn edges, paper grain or wax texture drawn in CSS.
- **Don't** put a label above a heading or a number; let the number carry its unit ("15 cents spread").
- **Don't** load anything from the network: fonts and assets ship inside the plugin.
