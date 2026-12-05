import { getComboBoxState, getNativeFunction, getSliderState, getToggleState } from '@juce-framework/webview';

import { normalise, type State } from './types';

// One interface for the plugin's parameters and engine, whether the page runs inside the plugin
// (JUCE relays and native functions) or in a browser (the simulated backend in mock.ts).

export interface ChoiceParam {
  index(): number;
  choices(): string[];
  set(index: number): void;
  subscribe(listener: () => void): void;
}

export interface NumberParam {
  value(): number;
  min(): number;
  max(): number;
  step(): number;
  set(value: number): void;
  subscribe(listener: () => void): void;
}

export interface ToggleParam {
  value(): boolean;
  set(value: boolean): void;
  subscribe(listener: () => void): void;
}

export interface Params {
  drum: ChoiceParam;
  mode: ChoiceParam;
  lugCount: NumberParam;
  strikesPerLug: NumberParam;
  average: NumberParam;
  threshold: NumberParam;
  input: ChoiceParam;
  slot: ChoiceParam;
  reference: ChoiceParam;
  scheme: ChoiceParam;
  snap: ToggleParam;
  a4: NumberParam;
  notation: ChoiceParam;
}

export type Action = 'resetAverage' | 'selectLug' | 'resetLugs' | 'clearSlot' | 'clearKit';

export interface Backend {
  inPlugin: boolean;
  params: Params;
  call(action: Action, ...args: number[]): void;
  getState(): Promise<State>;
  onState(listener: (state: State) => void): void;
}

function juceChoice(name: string, fallback: string[]): ChoiceParam {
  const state = getComboBoxState(name);
  const choices = () => (state.properties.choices.length > 0 ? state.properties.choices : fallback);
  return {
    index: () => Math.round(state.getChoiceIndex()) || 0,
    choices,
    set: (index) => state.setChoiceIndex(index),
    subscribe: (listener) => {
      state.valueChangedEvent.addListener(listener);
      state.propertiesChangedEvent.addListener(listener);
    },
  };
}

function juceNumber(name: string): NumberParam {
  const state = getSliderState(name);
  return {
    value: () => state.getScaledValue(),
    min: () => state.properties.start,
    max: () => state.properties.end,
    step: () => state.properties.interval || 0.01,
    set: (value) => {
      const { start, end, skew } = state.properties;
      const clamped = Math.min(end, Math.max(start, value));
      state.sliderDragStarted();
      state.setNormalisedValue(Math.pow((clamped - start) / (end - start), skew));
      state.sliderDragEnded();
    },
    subscribe: (listener) => {
      state.valueChangedEvent.addListener(listener);
      state.propertiesChangedEvent.addListener(listener);
    },
  };
}

function juceToggle(name: string): ToggleParam {
  const state = getToggleState(name);
  return {
    value: () => state.getValue(),
    set: (value) => state.setValue(value),
    subscribe: (listener) => {
      state.valueChangedEvent.addListener(listener);
      state.propertiesChangedEvent.addListener(listener);
    },
  };
}

export const choiceLists = {
  drum: ['Kick', 'Snare', 'Rack tom', 'Floor tom'],
  mode: ['Strike', 'Lugs'],
  input: ['Left + Right', 'Left', 'Right'],
  slot: ['Kick', 'Snare', 'Tom 1', 'Tom 2', 'Tom 3', 'Floor 1', 'Floor 2'],
  reference: ['Tom 1', 'Tom 2', 'Tom 3', 'Floor 1', 'Floor 2'],
  scheme: ['Fourths', 'Major thirds', 'Minor thirds', 'Major chord', 'Minor chord', 'Fifths'],
  notation: ['C D E', 'Do Re Mi'],
};

export function isInPlugin(): boolean {
  return window.__JUCE__?.initialisationData?.__juce__functions?.includes('getState') ?? false;
}

export function createJuceBackend(): Backend {
  const native = (name: string) => getNativeFunction(name);
  return {
    inPlugin: true,
    params: {
      drum: juceChoice('drum', choiceLists.drum),
      mode: juceChoice('mode', choiceLists.mode),
      lugCount: juceNumber('lugCount'),
      strikesPerLug: juceNumber('strikesPerLug'),
      average: juceNumber('average'),
      threshold: juceNumber('threshold'),
      input: juceChoice('input', choiceLists.input),
      slot: juceChoice('slot', choiceLists.slot),
      reference: juceChoice('reference', choiceLists.reference),
      scheme: juceChoice('scheme', choiceLists.scheme),
      snap: juceToggle('snap'),
      a4: juceNumber('a4'),
      notation: juceChoice('notation', choiceLists.notation),
    },
    call: (action, ...args) => void native(action)(...args),
    getState: async () => normalise(await native('getState')()),
    onState: (listener) => {
      window.__JUCE__.backend.addEventListener('state', (payload: unknown) => listener(normalise(payload)));
    },
  };
}
