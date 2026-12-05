// The "state" event the plugin sends 30 times a second (plugin/Source/StateMessage.cpp).

export interface Pitch {
  hz: number;
  midi: number;
  cents: number; // offset from the nearest note, -50 to +50
}

export interface LastStrike {
  valid: boolean;
  pitch: Pitch | null;
  confidence: number;
  level: number;
  clipped: boolean;
  glide: boolean;
  time: number;
}

export interface Average {
  count: number;
  capacity: number;
  pitch: Pitch | null;
  spread: number;
  strikes: number[]; // frequencies of the strikes in the average, oldest first
}

export interface Lug {
  measured: boolean;
  hz: number;
  cents: number; // offset from the mean of the measured lugs
  strikes: number;
  spread: number;
}

export interface Lugs {
  count: number;
  current: number;
  perLug: number;
  mean: Pitch | null;
  spread: number;
  items: Lug[];
}

export interface Target {
  pitch: Pitch;
  offset: number; // cents from the target
  outOfRange: boolean;
}

export interface KitSlot {
  pitch: Pitch | null;
  target: Target | null;
}

export interface State {
  v: number;
  time: number;
  level: number;
  floor: number;
  clipping: boolean;
  capturing: boolean;
  strikes: number;
  dropped: number;
  last: LastStrike;
  average: Average;
  lugs: Lugs;
  kit: KitSlot[];
}

// JUCE turns an empty var into null or leaves the key out; the interface treats both as "nothing".
export function normalise(raw: unknown): State {
  const s = raw as Partial<State>;
  const lugs = s.lugs ?? { count: 0, current: 0, perLug: 1, mean: null, spread: 0, items: [] };
  return {
    v: s.v ?? 1,
    time: s.time ?? 0,
    level: s.level ?? -300,
    floor: s.floor ?? -300,
    clipping: !!s.clipping,
    capturing: !!s.capturing,
    strikes: s.strikes ?? 0,
    dropped: s.dropped ?? 0,
    last: {
      valid: !!s.last?.valid,
      pitch: s.last?.pitch ?? null,
      confidence: s.last?.confidence ?? 0,
      level: s.last?.level ?? -300,
      clipped: !!s.last?.clipped,
      glide: !!s.last?.glide,
      time: s.last?.time ?? 0,
    },
    average: {
      count: s.average?.count ?? 0,
      capacity: s.average?.capacity ?? 1,
      pitch: s.average?.pitch ?? null,
      spread: s.average?.spread ?? 0,
      strikes: s.average?.strikes ?? [],
    },
    lugs: {
      count: lugs.count ?? 0,
      current: lugs.current ?? 0,
      perLug: lugs.perLug ?? 1,
      mean: lugs.mean ?? null,
      spread: lugs.spread ?? 0,
      items: (lugs.items ?? []).map((l) => ({
        measured: !!l.measured,
        hz: l.hz ?? 0,
        cents: l.cents ?? 0,
        strikes: l.strikes ?? 0,
        spread: l.spread ?? 0,
      })),
    },
    kit: (s.kit ?? []).map((k) => ({ pitch: k?.pitch ?? null, target: k?.target ?? null })),
  };
}
