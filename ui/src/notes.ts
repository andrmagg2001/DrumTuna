export type Naming = 'letters' | 'solfege';

const letters = ['C', 'C', 'D', 'D', 'E', 'F', 'F', 'G', 'G', 'A', 'A', 'B'];
const solfege = ['Do', 'Do', 'Re', 'Re', 'Mi', 'Fa', 'Fa', 'Sol', 'Sol', 'La', 'La', 'Si'];
const sharps = [false, true, false, true, false, false, true, false, true, false, true, false];

export interface NoteParts {
  name: string;
  sharp: boolean;
  octave: number;
}

// Scientific pitch notation: MIDI 60 is C4, MIDI 69 is A4.
export function noteParts(midi: number, naming: Naming): NoteParts {
  const pitchClass = ((midi % 12) + 12) % 12;
  return {
    name: (naming === 'letters' ? letters : solfege)[pitchClass],
    sharp: sharps[pitchClass],
    octave: Math.floor(midi / 12) - 1,
  };
}

// For running text and screen readers: "D#3", "Re#3".
export function noteText(midi: number, naming: Naming): string {
  const n = noteParts(midi, naming);
  return `${n.name}${n.sharp ? '#' : ''}${n.octave}`;
}

export function midiToHz(midi: number, a4: number): number {
  return a4 * Math.pow(2, (midi - 69) / 12);
}

export function centsBetween(fromHz: number, toHz: number): number {
  return 1200 * Math.log2(toHz / fromHz);
}

const minus = '−';

// Whole cents with a real minus sign: "+4", "−12", "0".
export function formatCents(cents: number): string {
  const rounded = Math.round(cents);
  if (rounded === 0) return '0';
  return rounded > 0 ? `+${rounded}` : `${minus}${Math.abs(rounded)}`;
}

export function formatHz(hz: number): string {
  return hz >= 100 ? hz.toFixed(1) : hz.toFixed(2);
}
