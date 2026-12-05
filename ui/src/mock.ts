import { choiceLists, type Action, type Backend, type ChoiceParam, type NumberParam, type ToggleParam } from './bridge';
import { centsBetween, midiToHz } from './notes';
import type { KitSlot, Lug, Pitch, State } from './types';

// A simulated plugin for working on the interface in a browser. Every value it produces is
// synthetic: realistic strikes, lugs and a small kit, in exactly the plugin's state format.

export type Scenario = 'live' | 'first' | 'clip' | 'quiet' | 'strike' | 'lugs';
export const scenarios: Scenario[] = ['live', 'first', 'clip', 'quiet', 'strike', 'lugs'];

type Listener = () => void;

function choice(choices: string[], initial: number): ChoiceParam & { listeners: Listener[] } {
  let index = initial;
  const listeners: Listener[] = [];
  return {
    listeners,
    index: () => index,
    choices: () => choices,
    set: (i) => {
      index = Math.max(0, Math.min(choices.length - 1, Math.round(i)));
      listeners.forEach((l) => l());
    },
    subscribe: (l) => void listeners.push(l),
  };
}

function number(min: number, max: number, step: number, initial: number): NumberParam {
  let value = initial;
  const listeners: Listener[] = [];
  return {
    value: () => value,
    min: () => min,
    max: () => max,
    step: () => step,
    set: (v) => {
      value = Math.min(max, Math.max(min, Math.round(v / step) * step));
      listeners.forEach((l) => l());
    },
    subscribe: (l) => void listeners.push(l),
  };
}

function toggle(initial: boolean): ToggleParam {
  let value = initial;
  const listeners: Listener[] = [];
  return {
    value: () => value,
    set: (v) => {
      value = v;
      listeners.forEach((l) => l());
    },
    subscribe: (l) => void listeners.push(l),
  };
}

// Small deterministic random generator, so the same scenario always looks the same.
function random(seed: number) {
  let state = seed >>> 0;
  return () => {
    state = (state * 1664525 + 1013904223) >>> 0;
    return state / 4294967296;
  };
}

function gaussian(next: () => number): number {
  return Math.sqrt(-2 * Math.log(next() + 1e-12)) * Math.cos(2 * Math.PI * next());
}

const schemeSteps: number[][] = [[5], [4], [3], [5, 3, 4], [5, 4, 3], [7]];
const tomRange: [number, number][] = [
  [35, 130], [130, 500], [70, 350], [70, 350], [70, 350], [50, 200], [50, 200],
];

// Same rules as engine/include/drumtuna/IntervalPlanner.h.
function planKit(measured: number[], reference: number, scheme: number, snap: boolean, a4: number, pitch: (hz: number) => Pitch): KitSlot[] {
  const plan: KitSlot[] = measured.map((hz) => ({ pitch: hz > 0 ? pitch(hz) : null, target: null }));
  const referenceSlot = 2 + reference;
  if (!(measured[referenceSlot] > 0)) return plan;

  const chain: number[] = [];
  for (let slot = 2; slot < 7; ++slot) if (measured[slot] > 0) chain.push(slot);
  const referencePosition = chain.indexOf(referenceSlot);
  let referenceMidi = 69 + 12 * Math.log2(measured[referenceSlot] / a4);
  if (snap) referenceMidi = Math.round(referenceMidi);
  const steps = schemeSteps[scheme] ?? [5];
  const step = (i: number) => steps[i % steps.length];

  chain.forEach((slot, position) => {
    let midi = referenceMidi;
    for (let s = position; s < referencePosition; ++s) midi += step(s);
    for (let s = referencePosition; s < position; ++s) midi -= step(s);
    const targetHz = midiToHz(midi, a4);
    const [low, high] = tomRange[slot];
    plan[slot].target = {
      pitch: pitch(targetHz),
      offset: centsBetween(targetHz, measured[slot]),
      outOfRange: targetHz < low || targetHz > high,
    };
  });
  return plan;
}

export function createMockBackend(scenario: Scenario): Backend {
  const params = {
    drum: choice(choiceLists.drum, 2),
    mode: choice(choiceLists.mode, scenario === 'lugs' ? 1 : 0),
    lugCount: number(3, 16, 1, 6),
    strikesPerLug: number(1, 8, 1, 2),
    average: number(1, 16, 1, 4),
    threshold: number(6, 36, 1, 18),
    input: choice(choiceLists.input, 0),
    slot: choice(choiceLists.slot, 2),
    reference: choice(choiceLists.reference, 0),
    scheme: choice(choiceLists.scheme, 0),
    snap: toggle(true),
    a4: number(415, 466, 0.1, 440),
    notation: choice(choiceLists.notation, 0),
  };

  const next = random(7);
  // A small synthetic kit: kick, snare, a 10" rack tom and a 14" floor tom.
  const kit = [58.4, 196.6, 0, 0, 0, 107.2, 0];
  const tomBase = midiToHz(50, 440) * Math.pow(2, 4 / 1200); // D3, 4 cents sharp
  const lugOffsets = [1.5, -2, -11, 3, 0.5, 2.5, -1, 4, -3, 1, 2, -2, 0, 3, -1, 1];

  let time = 0;
  let level = scenario === 'quiet' ? -140 : -62;
  let strikes = 0;
  let nextStrikeAt = 0.8;
  let capturingUntil = -1;
  let clipUntil = -1;
  let last: State['last'] = { valid: false, pitch: null, confidence: 0, level: -300, clipped: false, glide: false, time: 0 };
  let averageHz: number[] = [];
  let lugStrikes: number[][] = [];
  let freshVisit: boolean[] = [];
  let currentLug = 0;
  const listeners: ((state: State) => void)[] = [];

  const a4 = () => params.a4.value();
  const pitch = (hz: number): Pitch => {
    const midi = 69 + 12 * Math.log2(hz / a4());
    const rounded = Math.round(midi);
    return { hz, midi: rounded, cents: (midi - rounded) * 100 };
  };
  const mean = (values: number[]) => Math.pow(2, values.reduce((sum, hz) => sum + Math.log2(hz), 0) / values.length);
  const spread = (values: number[]) => {
    if (values.length < 2) return 0;
    const m = mean(values);
    const squares = values.reduce((sum, hz) => sum + Math.pow(centsBetween(m, hz), 2), 0);
    return Math.sqrt(squares / (values.length - 1));
  };

  const resetLugs = () => {
    lugStrikes = Array.from({ length: 16 }, () => []);
    freshVisit = Array.from({ length: 16 }, () => false);
    currentLug = 0;
  };
  const visit = (lug: number) => {
    currentLug = lug;
    freshVisit[lug] = true;
  };
  resetLugs();

  function strike() {
    const lugs = params.mode.index() === 1;
    const clipped = scenario === 'clip';
    let hz: number;
    if (clipped) {
      // Like the engine: a clipped strike is shown but never counted.
      hz = tomBase * Math.pow(2, (1.4 * gaussian(next)) / 1200);
    } else if (lugs) {
      hz = tomBase * 1.593 * Math.pow(2, (lugOffsets[currentLug] + 0.6 * gaussian(next)) / 1200);
      if (freshVisit[currentLug]) {
        lugStrikes[currentLug] = [];
        freshVisit[currentLug] = false;
      }
      lugStrikes[currentLug].push(hz);
      if (lugStrikes[currentLug].length >= params.strikesPerLug.value()) visit((currentLug + 1) % params.lugCount.value());
    } else {
      hz = tomBase * Math.pow(2, (1.4 * gaussian(next)) / 1200);
      averageHz.push(hz);
      while (averageHz.length > params.average.value()) averageHz.shift();
      kit[params.slot.index()] = mean(averageHz);
    }
    last = { valid: true, pitch: pitch(hz), confidence: 0.92, level: clipped ? 0 : -9, clipped, glide: next() < 0.3, time };
    level = clipped ? 0 : -8.5;
    capturingUntil = time + 0.37;
    if (clipped) clipUntil = time + 1;
    ++strikes;
  }

  // Still scenarios: a settled reading, for screenshots and design review.
  if (scenario === 'strike') {
    for (let i = 0; i < 4; ++i) strike();
    capturingUntil = -1;
    level = -31;
  }
  if (scenario === 'lugs') {
    for (let i = 0; i < 12; ++i) strike();
    visit(2);
    freshVisit[2] = false; // lug 3 has just been struck twice on this visit
    capturingUntil = -1;
    level = -34;
  }

  function state(): State {
    const lugCount = params.lugCount.value();
    const items: Lug[] = [];
    const measured = lugStrikes.slice(0, lugCount).filter((s) => s.length > 0);
    const lugMean = measured.length > 0 ? mean(measured.map(mean)) : 0;
    for (let i = 0; i < lugCount; ++i) {
      const s = lugStrikes[i];
      items.push(
        s.length > 0
          ? { measured: true, hz: mean(s), cents: centsBetween(lugMean, mean(s)), strikes: s.length, spread: spread(s) }
          : { measured: false, hz: 0, cents: 0, strikes: 0, spread: 0 },
      );
    }
    const offsets = items.filter((l) => l.measured).map((l) => l.cents);
    return {
      v: 1,
      time,
      level,
      floor: -62,
      clipping: time < clipUntil,
      capturing: time < capturingUntil,
      strikes,
      dropped: 0,
      last,
      average: {
        count: averageHz.length,
        capacity: params.average.value(),
        pitch: averageHz.length > 0 ? pitch(mean(averageHz)) : null,
        spread: spread(averageHz),
        strikes: [...averageHz],
      },
      lugs: {
        count: lugCount,
        current: currentLug,
        perLug: params.strikesPerLug.value(),
        mean: lugMean > 0 ? pitch(lugMean) : null,
        spread: offsets.length > 1 ? Math.max(...offsets) - Math.min(...offsets) : 0,
        items,
      },
      kit: planKit(kit, params.reference.index(), params.scheme.index(), params.snap.value(), a4(), pitch),
    };
  }

  const animated = scenario === 'live' || scenario === 'clip';

  setInterval(() => {
    time += 1 / 30;
    if (animated && time >= nextStrikeAt) {
      strike();
      nextStrikeAt = time + 1.5 + next() * 0.6;
    }
    const floor = scenario === 'quiet' ? -140 : -62 + 1.5 * gaussian(next);
    level = Math.max(floor, level - 24 / 30);
    const s = state();
    listeners.forEach((l) => l(s));
  }, 1000 / 30);

  return {
    inPlugin: false,
    params,
    call: (action: Action, ...args: number[]) => {
      if (action === 'resetAverage') averageHz = [];
      if (action === 'resetLugs') resetLugs();
      if (action === 'selectLug') visit(Math.max(0, Math.min(params.lugCount.value() - 1, args[0] ?? 0)));
      if (action === 'clearSlot') kit[args[0] ?? 0] = 0;
      if (action === 'clearKit') kit.fill(0);
    },
    getState: async () => state(),
    onState: (listener) => void listeners.push(listener),
  };
}
