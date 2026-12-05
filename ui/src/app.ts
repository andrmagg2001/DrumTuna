import type { Backend, ChoiceParam } from './bridge';
import { icons, pencilLoop, sharpGlyph } from './icons';
import { centsBetween, formatCents, formatHz, midiToHz, noteParts, noteText, type Naming } from './notes';
import type { Pitch, State } from './types';

const inTuneCents = 3;
const evenCents = 3;
const strikeRange = 50; // the strike scale spans ±50 cents
const lugRange = 25; // the lug scale spans ±25 cents around the mean
const noInputDb = -100;

const slotNames = ['Kick', 'Snare', 'Tom 1', 'Tom 2', 'Tom 3', 'Floor 1', 'Floor 2'];
const drumNames = ['Kick', 'Snare', 'Rack tom', 'Floor tom'];
const slotDrum = [0, 1, 2, 2, 2, 3, 3]; // the analysis preset that suits each kit slot

// The kit seen from above, drummer at the bottom: centre (% of the map) and diameter (% of its width).
const kitLayout = [
  { x: 50, y: 66, d: 32 },
  { x: 17, y: 58, d: 22 },
  { x: 33, y: 26, d: 18 },
  { x: 54, y: 19, d: 19 },
  { x: 75, y: 25, d: 20 },
  { x: 82, y: 58, d: 25 },
  { x: 80, y: 87, d: 21 },
];

const svgNs = 'http://www.w3.org/2000/svg';

function element<T extends HTMLElement>(id: string): T {
  return document.getElementById(id) as T;
}

function svg(tag: string, attributes: Record<string, string | number>): SVGElement {
  const node = document.createElementNS(svgNs, tag);
  for (const [key, value] of Object.entries(attributes)) node.setAttribute(key, String(value));
  return node;
}

function setText(node: HTMLElement, text: string) {
  if (node.textContent !== text) node.textContent = text;
}

function setHtml(node: HTMLElement, html: string) {
  if (node.innerHTML !== html) node.innerHTML = html;
}

export class App {
  private state: State | null = null;
  private lastStrikeCount = -1;
  private noInputSince = Number.POSITIVE_INFINITY;
  private needleTarget: number | null = null;
  private needleShown = 0;
  private needleTime = 0;
  private settingsOpen = false;
  private readonly reducedMotion = window.matchMedia('(prefers-reduced-motion: reduce)');

  private readonly app = element<HTMLDivElement>('app');
  private readonly note = element<HTMLParagraphElement>('note');
  private readonly cents = element<HTMLSpanElement>('cents');
  private readonly verdict = element<HTMLSpanElement>('verdict');
  private readonly hz = element<HTMLSpanElement>('hz');
  private readonly status = element<HTMLParagraphElement>('status');
  private readonly count = element<HTMLSpanElement>('count');
  private readonly resetButton = element<HTMLButtonElement>('reset-button');
  private readonly announce = element<HTMLParagraphElement>('announce');
  private readonly scaleHost = element<HTMLDivElement>('scale');
  private readonly meter = element<HTMLDivElement>('meter');
  private readonly meterFill = element<HTMLSpanElement>('meter-fill');
  private readonly meterThreshold = element<HTMLSpanElement>('meter-threshold');
  private readonly kitPanel = element<HTMLDivElement>('kit-panel');
  private readonly lugsPanel = element<HTMLDivElement>('lugs-panel');
  private readonly settingsPanel = element<HTMLDivElement>('settings-panel');
  private readonly settingsButton = element<HTMLButtonElement>('settings-button');

  private scale!: {
    root: SVGSVGElement;
    dots: SVGGElement;
    needle: SVGGElement;
    range: number;
  };
  private drums: HTMLButtonElement[] = [];
  private lugs: HTMLButtonElement[] = [];
  private renderedLugCount = -1;
  private renderedScaleMode = -1;
  private settingsControls: (() => void)[] = [];
  private scaleNarrow = false;
  private noInput = false;

  constructor(private readonly backend: Backend) {
    this.settingsButton.innerHTML = icons.settings;
    this.confirmButton(element('clear-kit'), `${icons.erase}<span>Clear kit</span>`, () => {
      const drums = this.state?.kit.filter((slot) => slot.pitch).length ?? 0;
      return `Clear ${drums} drum${drums === 1 ? '' : 's'}?`;
    }, () => backend.call('clearKit'));
    this.confirmButton(element('restart-lugs'), `${icons.restart}<span>Restart</span>`, () => {
      const lugs = this.state?.lugs.items.filter((lug) => lug.measured).length ?? 0;
      return `Clear ${lugs} lug reading${lugs === 1 ? '' : 's'}?`;
    }, () => backend.call('resetLugs'));

    this.buildModeSwitch();
    this.buildKit();
    this.buildLugTools();
    this.buildSettings();
    this.bindParams();

    this.settingsButton.addEventListener('click', () => this.toggleSettings(!this.settingsOpen));
    element<HTMLButtonElement>('settings-done').addEventListener('click', () => this.toggleSettings(false));
    this.resetButton.addEventListener('click', () => {
      if (this.mode() === 1) backend.call('selectLug', ((this.state?.lugs.current ?? 0) + 1) % Math.max(1, this.lugCount()));
      else backend.call('resetAverage');
    });
    document.addEventListener('keydown', (event) => {
      if (event.key === 'Escape' && this.settingsOpen) this.toggleSettings(false);
    });

    // Kit map and lug ring stay round: their square is sized from the space available.
    const observer = new ResizeObserver((entries) => {
      for (const entry of entries) {
        const area = entry.target.firstElementChild as HTMLElement | null;
        if (!area) continue;
        const side = Math.floor(Math.min(entry.contentRect.width, entry.contentRect.height));
        area.style.width = `${side}px`;
        area.style.height = `${side}px`;
        area.dataset.size = side < 300 ? 'small' : 'regular';
      }
    });
    for (const map of document.querySelectorAll('.map')) observer.observe(map);
    new ResizeObserver(() => {
      const narrow = this.scaleHost.clientWidth < 560;
      if (narrow !== this.scaleNarrow) {
        this.scaleNarrow = narrow;
        this.renderedScaleMode = -1;
        if (this.state) this.render(this.state, false);
      }
    }).observe(this.scaleHost);

    this.refreshLayout();
    requestAnimationFrame((time) => this.animate(time));
  }

  update(state: State) {
    const fresh = this.state === null || state.strikes !== this.lastStrikeCount;
    this.state = state;
    this.trackStrikes(state);
    this.render(state, fresh);
  }

  // ---------- parameters ----------

  private mode(): number {
    return this.backend.params.mode.index();
  }

  private naming(): Naming {
    return this.backend.params.notation.index() === 1 ? 'solfege' : 'letters';
  }

  private lugCount(): number {
    return Math.round(this.backend.params.lugCount.value());
  }

  private bindParams() {
    const { params } = this.backend;
    const refresh = () => this.refreshLayout();
    for (const param of [params.mode, params.slot, params.drum, params.notation, params.scheme, params.reference]) param.subscribe(refresh);
    for (const param of [params.lugCount, params.strikesPerLug, params.average, params.threshold, params.a4]) param.subscribe(refresh);
    params.input.subscribe(refresh);
    params.snap.subscribe(refresh);
  }

  private refreshLayout() {
    const mode = this.mode();
    this.app.dataset.mode = mode === 1 ? 'lugs' : 'strike';
    for (const button of this.app.querySelectorAll<HTMLButtonElement>('#mode-switch button'))
      button.setAttribute('aria-checked', String(Number(button.dataset.index) === mode));

    const slot = this.backend.params.slot.index();
    setText(element('armed-slot'), slotNames[slot] ?? 'Tom 1');
    setText(element('armed-drum'), drumNames[this.backend.params.drum.index()] ?? '');

    this.kitPanel.hidden = this.settingsOpen || mode === 1;
    this.lugsPanel.hidden = this.settingsOpen || mode === 0;
    this.settingsPanel.hidden = !this.settingsOpen;

    this.fillSelect(element('scheme'), this.backend.params.scheme);
    this.fillSelect(element('reference'), this.backend.params.reference, (name) => `from ${name}`);
    element<HTMLInputElement>('snap').checked = this.backend.params.snap.value();

    if (this.renderedLugCount !== this.lugCount()) this.buildRing();
    this.settingsControls.forEach((refresh) => refresh());
    if (this.state) this.render(this.state, false);
  }

  private fillSelect(select: HTMLSelectElement, param: ChoiceParam, label = (name: string) => name) {
    const choices = param.choices();
    if (select.options.length !== choices.length) {
      select.innerHTML = '';
      choices.forEach((name, index) => select.add(new Option(label(name), String(index))));
      select.onchange = () => param.set(Number(select.value));
    }
    select.value = String(param.index());
  }

  private toggleSettings(open: boolean) {
    this.settingsOpen = open;
    this.settingsButton.setAttribute('aria-expanded', String(open));
    this.refreshLayout();
    if (open) element<HTMLButtonElement>('settings-done').focus();
    else this.settingsButton.focus();
  }

  // ---------- building ----------

  private buildModeSwitch() {
    const buttons = [...this.app.querySelectorAll<HTMLButtonElement>('#mode-switch button')];
    for (const button of buttons) {
      button.addEventListener('click', () => this.backend.params.mode.set(Number(button.dataset.index)));
      button.addEventListener('keydown', (event) => {
        if (event.key !== 'ArrowLeft' && event.key !== 'ArrowRight') return;
        event.preventDefault();
        const next = event.key === 'ArrowRight' ? 1 : 0;
        this.backend.params.mode.set(next);
        buttons[next].focus();
      });
    }
  }

  private buildKit() {
    const map = element<HTMLDivElement>('kit-map');
    this.drums = kitLayout.map((place, slot) => {
      const drum = document.createElement('button');
      drum.type = 'button';
      drum.className = 'drum';
      drum.style.left = `${place.x}%`;
      drum.style.top = `${place.y}%`;
      drum.style.width = `${place.d}%`;
      drum.style.height = `${place.d}%`;
      drum.innerHTML = `${pencilLoop}<span class="tape">${slotNames[slot]}</span><span class="drum-reading"></span><span class="drum-target"></span>`;
      drum.addEventListener('click', () => {
        this.backend.params.slot.set(slot);
        this.backend.params.drum.set(slotDrum[slot]);
      });
      map.append(drum);
      return drum;
    });
    element<HTMLInputElement>('snap').addEventListener('change', (event) =>
      this.backend.params.snap.set((event.target as HTMLInputElement).checked),
    );
  }

  private confirmButton(button: HTMLButtonElement, idle: string, question: () => string, action: () => void) {
    let timer = 0;
    const reset = () => {
      window.clearTimeout(timer);
      button.dataset.confirm = 'false';
      button.innerHTML = idle;
    };
    button.addEventListener('click', () => {
      if (button.dataset.confirm === 'true') {
        reset();
        action();
        return;
      }
      button.dataset.confirm = 'true';
      button.innerHTML = `${icons.erase}<span>${question()}</span>`;
      timer = window.setTimeout(reset, 3000);
    });
    button.addEventListener('blur', reset);
    reset();
  }

  private stepper(label: string, get: () => number, set: (value: number) => void, min: () => number, max: () => number, step = 1, format = (v: number) => String(v)) {
    const root = document.createElement('div');
    root.className = 'stepper';
    root.setAttribute('role', 'group');
    root.setAttribute('aria-label', label);
    root.innerHTML = `<button type="button" aria-label="Fewer">${icons.minus}</button><output></output><button type="button" aria-label="More">${icons.plus}</button>`;
    const [down, up] = root.querySelectorAll('button');
    const output = root.querySelector('output')!;
    const refresh = () => {
      const value = get();
      output.textContent = format(value);
      down.disabled = value <= min() + 1e-9;
      up.disabled = value >= max() - 1e-9;
    };
    down.addEventListener('click', () => set(Math.max(min(), get() - step)));
    up.addEventListener('click', () => set(Math.min(max(), get() + step)));
    this.settingsControls.push(refresh);
    refresh();
    return root;
  }

  private buildLugTools() {
    const { lugCount, strikesPerLug } = this.backend.params;
    const tools = element<HTMLDivElement>('lug-tools');
    tools.append(
      this.stepper('Lugs on this head', () => lugCount.value(), (v) => lugCount.set(v), () => lugCount.min(), () => lugCount.max(), 1, (v) => `${v} lugs`),
      this.stepper('Strikes per lug', () => strikesPerLug.value(), (v) => strikesPerLug.set(v), () => strikesPerLug.min(), () => strikesPerLug.max(), 1, (v) => `${v}×`),
    );
  }

  private buildRing() {
    const ring = element<HTMLDivElement>('ring');
    const count = this.lugCount();
    ring.innerHTML = `<div class="rim"></div><div class="head"></div><div class="ring-centre"><span class="ring-spread" id="ring-spread"></span><span class="ring-verdict" id="ring-verdict"></span></div>`;
    this.lugs = [];
    for (let lug = 0; lug < count; ++lug) {
      // Lug 1 at twelve o'clock, then clockwise as the drummer sees the head.
      const angle = (-90 + (360 * lug) / count) * (Math.PI / 180);
      const button = document.createElement('button');
      button.type = 'button';
      button.className = 'lug';
      button.style.left = `${50 + 45 * Math.cos(angle)}%`;
      button.style.top = `${50 + 45 * Math.sin(angle)}%`;
      button.innerHTML = `${pencilLoop}<span class="tape">${lug + 1}</span><span class="lug-offset"></span>`;
      button.addEventListener('click', () => this.backend.call('selectLug', lug));
      ring.append(button);
      this.lugs.push(button);
    }
    this.renderedLugCount = count;
  }

  private segmented(label: string, param: ChoiceParam, names?: string[]) {
    const root = document.createElement('div');
    root.className = 'segmented segmented--small';
    root.setAttribute('role', 'radiogroup');
    root.setAttribute('aria-label', label);
    const buttons = (names ?? param.choices()).map((name, index) => {
      const button = document.createElement('button');
      button.type = 'button';
      button.setAttribute('role', 'radio');
      button.textContent = name;
      button.addEventListener('click', () => param.set(index));
      root.append(button);
      return button;
    });
    this.settingsControls.push(() => buttons.forEach((b, i) => b.setAttribute('aria-checked', String(i === param.index()))));
    return root;
  }

  private row(title: string, control: HTMLElement, help = '', value?: () => string) {
    const row = document.createElement('div');
    row.className = 'row';
    const head = document.createElement('div');
    head.className = 'row-head';
    head.innerHTML = `<span class="caps">${title}</span>`;
    if (value) {
      const output = document.createElement('span');
      output.className = 'row-value';
      head.append(output);
      this.settingsControls.push(() => setText(output, value()));
    }
    row.append(head, control);
    if (help) {
      const p = document.createElement('p');
      p.className = 'row-help';
      p.textContent = help;
      row.append(p);
    }
    return row;
  }

  private buildSettings() {
    const { params } = this.backend;
    const body = element<HTMLDivElement>('settings-body');

    const threshold = document.createElement('input');
    threshold.type = 'range';
    threshold.className = 'range';
    threshold.setAttribute('aria-label', 'Strike threshold');
    threshold.addEventListener('input', () => params.threshold.set(Number(threshold.value)));
    this.settingsControls.push(() => {
      threshold.min = String(params.threshold.min());
      threshold.max = String(params.threshold.max());
      threshold.step = '1';
      if (document.activeElement !== threshold) threshold.value = String(params.threshold.value());
    });

    const a4 = this.stepper('Reference A4', () => params.a4.value(), (v) => params.a4.set(Math.round(v * 10) / 10), () => params.a4.min(), () => params.a4.max(), 1, (v) => `${v.toFixed(1)} Hz`);

    body.append(
      this.row('Drum', this.segmented('Drum', params.drum, drumNames), 'Sets the pitch range the analysis listens to.'),
      this.row('Strikes averaged', this.stepper('Strikes averaged', () => params.average.value(), (v) => params.average.set(v), () => params.average.min(), () => params.average.max())),
      this.row('Strike threshold', threshold, 'Lower it if soft strikes are missed, raise it if noise triggers readings.', () => `${Math.round(params.threshold.value())} dB above the room`),
      this.row('Input', this.segmented('Input', params.input)),
      this.row('Reference A4', a4, 'Every note and target is measured from this pitch.'),
      this.row('Note names', this.segmented('Note names', params.notation)),
    );
  }

  private buildScale(mode: number) {
    const range = mode === 1 ? lugRange : strikeRange;
    const root = svg('svg', { role: 'img', 'aria-hidden': 'true' }) as SVGSVGElement;
    const x = (cents: number) => `${50 + (50 * cents) / range}%`;

    const zone = svg('rect', { class: 'zone', x: x(-inTuneCents), y: 12, width: `${(100 * inTuneCents) / range}%`, height: 34 });
    root.append(zone);

    const minor = mode === 1 ? 1 : 5;
    for (let c = -range; c <= range; c += minor) {
      const major = c % (mode === 1 ? 5 : 25) === 0;
      const top = c === 0 ? 10 : major ? 22 : mode === 1 ? 37 : 32;
      root.append(svg('line', { class: major ? 'tick tick--major' : 'tick', x1: x(c), x2: x(c), y1: top, y2: 46 }));
    }
    const labelStep = mode === 1 ? (this.scaleNarrow ? 10 : 5) : 25;
    for (let c = -range + (mode === 1 && this.scaleNarrow ? 5 : 0); c <= range; c += labelStep) {
      if (c === 0) continue;
      const anchor = c === -range ? 'start' : c === range ? 'end' : 'middle';
      const label = svg('text', { class: 'label', x: x(c), y: 64, 'text-anchor': anchor });
      label.textContent = formatCents(c);
      root.append(label);
    }

    const dots = svg('g', {}) as SVGGElement;
    root.append(dots);
    const needle = svg('g', { class: 'needle' }) as SVGGElement;
    needle.append(svg('line', { x1: '50%', x2: '50%', y1: 6, y2: 48 }));
    root.append(needle);

    const zero = document.createElement('span');
    zero.className = 'tape scale-zero';
    zero.textContent = mode === 1 ? 'Mean' : '0';
    this.scaleHost.replaceChildren(root, zero);
    this.scale = { root, dots, needle, range };
    this.renderedScaleMode = mode;
  }

  // ---------- strikes ----------

  private trackStrikes(state: State) {
    if (this.lastStrikeCount >= 0 && state.strikes > this.lastStrikeCount && state.last.valid) this.announceStrike(state);
    this.lastStrikeCount = state.strikes;
  }

  private announceStrike(state: State) {
    if (this.mode() === 1) {
      const lug = state.lugs.items[state.lugs.current === 0 ? state.lugs.count - 1 : state.lugs.current - 1];
      if (lug?.measured) this.announce.textContent = `Lug, ${formatCents(lug.cents)} cents from the mean`;
      return;
    }
    const pitch = state.average.pitch ?? state.last.pitch;
    if (pitch) this.announce.textContent = `${noteText(pitch.midi, this.naming())}, ${formatCents(pitch.cents)} cents`;
  }

  // ---------- rendering ----------

  private render(state: State, fresh: boolean) {
    const mode = this.mode();
    if (this.renderedScaleMode !== mode) this.buildScale(mode);
    this.renderMeter(state);
    this.renderStatus(state);
    if (mode === 1) this.renderLugReadout(state);
    else this.renderStrikeReadout(state);
    this.renderKit(state);
    this.renderLugs(state);
    if (fresh) this.lastStrikeCount = state.strikes;
  }

  private renderMeter(state: State) {
    const position = (db: number) => Math.min(1, Math.max(0, (db + 60) / 60));
    const trigger = state.floor + this.backend.params.threshold.value();
    this.meterFill.style.width = `${100 * position(state.level)}%`;
    this.meterThreshold.style.left = `${100 * position(trigger)}%`;
    this.meter.dataset.hot = String(state.level > trigger);
    this.meter.dataset.clip = String(state.clipping);
    this.meter.setAttribute('aria-valuenow', String(Math.round(Math.max(-60, state.level))));
  }

  private renderStatus(state: State) {
    const now = performance.now();
    if (state.level < noInputDb) this.noInputSince = Math.min(this.noInputSince, now);
    else this.noInputSince = Number.POSITIVE_INFINITY;

    this.noInput = now - this.noInputSince > 1500;
    let text = 'Listening';
    let tone = 'idle';
    if (this.noInput) {
      text = 'No input signal · check the audio input';
      tone = 'warn';
    } else if (state.clipping) {
      text = 'Clipping · lower the input gain';
      tone = 'warn';
    } else if (state.capturing) {
      text = 'Measuring';
      tone = 'live';
    } else if (state.strikes > 0 && !state.last.valid) {
      text = 'No clear pitch · strike again';
      tone = 'warn';
    } else if (state.strikes > 0 && state.last.confidence < 0.35) {
      text = 'Unsure reading · strike again';
      tone = 'warn';
    }
    setText(this.status, text);
    this.status.dataset.tone = tone;
  }

  private renderNote(midi: number | null, dim = false, empty = 'Strike the drum') {
    if (midi === null) {
      setHtml(this.note, empty);
      this.note.removeAttribute('aria-label');
      this.note.dataset.empty = 'true';
      this.note.dataset.dim = 'false';
      return;
    }
    const parts = noteParts(midi, this.naming());
    setHtml(this.note, `<span>${parts.name}</span>${parts.sharp ? sharpGlyph : ''}<span class="note-octave">${parts.octave}</span>`);
    this.note.setAttribute('aria-label', noteText(midi, this.naming()));
    this.note.dataset.empty = 'false';
    this.note.dataset.dim = String(dim);
  }

  private renderStrikeReadout(state: State) {
    const pitch: Pitch | null = state.average.pitch ?? (state.last.valid ? state.last.pitch : null);
    const clipped = state.clipping || (state.last.valid && state.last.clipped && state.average.count === 0);
    const unsure = state.last.valid && state.last.confidence < 0.35;
    this.renderNote(pitch ? pitch.midi : null, unsure || clipped, this.noInput ? 'No input' : 'Strike the drum');

    if (pitch) {
      setHtml(this.cents, `${formatCents(pitch.cents)}<span class="cents-unit">cents</span>`);
      const off = Math.abs(pitch.cents) > inTuneCents;
      setText(this.verdict, clipped ? 'Clipped strike: not counted' : !off ? 'In tune' : pitch.cents > 0 ? 'Sharp' : 'Flat');
      this.verdict.dataset.tone = clipped ? 'warn' : 'idle';
      setText(this.hz, `${formatHz(pitch.hz)} Hz`);
    } else {
      setHtml(this.cents, '');
      setText(
        this.verdict,
        this.noInput
          ? 'Check the interface input, and the channel in Settings: Left + Right, Left or Right.'
          : 'Near the center, with steady, medium strikes. The note appears as each strike rings.',
      );
      this.verdict.dataset.tone = 'idle';
      setText(this.hz, '');
    }

    // One dot per recent strike at its exact offset from the note the average sits on.
    const noteHz = pitch ? midiToHz(pitch.midi, this.backend.params.a4.value()) : 0;
    const offsets = pitch ? state.average.strikes.map((hz) => centsBetween(noteHz, hz)) : [];
    this.drawDots(offsets.map((cents, i) => ({ cents, className: i === offsets.length - 1 ? 'dot dot--latest' : 'dot', label: '' })));
    this.needleTarget = pitch ? pitch.cents : null;

    const { count, capacity, spread } = state.average;
    setHtml(
      this.count,
      count === 0
        ? `Average of ${capacity} strike${capacity === 1 ? '' : 's'}`
        : `<strong>${count}</strong> of ${capacity} strikes${count > 1 ? ` · spread ${spread.toFixed(1)} cents` : ''}`,
    );
    setHtml(this.resetButton, `${icons.restart}<span>New average</span>`);
    this.resetButton.disabled = count === 0;
  }

  private renderLugReadout(state: State) {
    const { lugs } = state;
    const current = lugs.items[lugs.current];
    setHtml(this.note, `<span class="note-prefix">Lug</span><span>${lugs.current + 1}</span>`);
    this.note.setAttribute('aria-label', `Lug ${lugs.current + 1}`);
    this.note.dataset.empty = 'false';

    const visitedNow = current?.measured && current.strikes > 0;
    if (current && visitedNow && lugs.items.filter((l) => l.measured).length > 1) {
      setHtml(this.cents, `${formatCents(current.cents)}<span class="cents-unit">cents</span>`);
      const off = Math.abs(current.cents) > evenCents;
      const clipped = state.clipping && state.last.clipped;
      setHtml(this.verdict, clipped ? 'Clipped strike: not counted' : !off ? 'Even' : current.cents < 0 ? `Tighten` : `Loosen`);
      this.verdict.dataset.tone = off || clipped ? 'warn' : 'idle';
      setText(this.hz, `${formatHz(current.hz)} Hz`);
      this.note.dataset.dim = 'false';
    } else {
      setHtml(this.cents, '');
      setText(
        this.verdict,
        this.noInput
          ? 'No input. Check the interface input, and the channel in Settings.'
          : `Strike 3 to 5 cm from the rim, in front of lug ${lugs.current + 1}`,
      );
      this.verdict.dataset.tone = this.noInput ? 'warn' : 'idle';
      setText(this.hz, '');
      this.note.dataset.dim = 'true';
    }

    const dots = lugs.items
      .map((lug, index) => ({ lug, index }))
      .filter(({ lug }) => lug.measured)
      .map(({ lug, index }) => ({
        cents: lug.cents,
        className: Math.abs(lug.cents) > evenCents ? 'dot dot--off' : 'dot dot--lug',
        label: String(index + 1),
      }));
    this.drawDots(dots);
    this.needleTarget = null;

    const done = current?.strikes ?? 0;
    setHtml(this.count, `<strong>${Math.min(done, lugs.perLug)}</strong> of ${lugs.perLug} strike${lugs.perLug === 1 ? '' : 's'} on lug ${lugs.current + 1} of ${lugs.count}`);
    setHtml(this.resetButton, `${icons.up.replace('<svg', '<svg style="transform:rotate(90deg)"')}<span>Next lug</span>`);
    this.resetButton.disabled = false;
  }

  private drawDots(dots: { cents: number; className: string; label: string }[]) {
    const { dots: group, range } = this.scale;
    const signature = dots.map((d) => `${d.cents.toFixed(1)}${d.className}${d.label}`).join('|');
    if (group.dataset.signature === signature) return;
    group.dataset.signature = signature;
    group.replaceChildren();
    const position = (cents: number) => `${50 + (50 * Math.max(-range, Math.min(range, cents))) / range}%`;
    const sorted = [...dots].sort((a, b) => a.cents - b.cents);
    for (const dot of sorted)
      group.append(svg('circle', { class: dot.className, cx: position(dot.cents), cy: 39, r: dot.label ? 4.5 : 3.6 }));

    const clusters: { cents: number[]; labels: string[] }[] = [];
    const gap = this.scaleNarrow ? range / 10 : range / 16;
    for (const dot of sorted.filter((d) => d.label)) {
      const last = clusters[clusters.length - 1];
      if (last && dot.cents - last.cents[last.cents.length - 1] < gap) {
        last.cents.push(dot.cents);
        last.labels.push(dot.label);
      } else {
        clusters.push({ cents: [dot.cents], labels: [dot.label] });
      }
    }
    for (const cluster of clusters) {
      const middle = cluster.cents.reduce((sum, c) => sum + c, 0) / cluster.cents.length;
      const text = svg('text', { class: 'lug-number', x: position(middle), y: 27 });
      text.textContent = cluster.labels.join('\u00b7');
      group.append(text);
    }
  }

  private renderKit(state: State) {
    const armed = this.backend.params.slot.index();
    const naming = this.naming();
    this.drums.forEach((drum, slot) => {
      const entry = state.kit[slot];
      const reading = drum.querySelector<HTMLSpanElement>('.drum-reading')!;
      const target = drum.querySelector<HTMLSpanElement>('.drum-target')!;
      drum.setAttribute('aria-pressed', String(slot === armed));
      drum.dataset.measured = String(!!entry?.pitch);

      if (entry?.pitch) {
        setHtml(reading, `${noteText(entry.pitch.midi, naming)}<small>${formatCents(entry.pitch.cents)}</small>`);
      } else {
        setHtml(reading, '<span class="drum-empty">—</span>');
      }

      if (entry?.target) {
        const t = entry.target;
        const name = noteText(t.pitch.midi, naming);
        const isReference = slot === 2 + this.backend.params.reference.index();
        drum.classList.toggle('drum--reference', isReference);
        if (t.outOfRange) setHtml(target, `<span class="target-note">${name}</span> out of range`);
        else if (isReference) setHtml(target, '');
        else if (Math.abs(t.offset) <= inTuneCents) setHtml(target, `<span class="target-note">${name}</span> on target`);
        else setHtml(target, `<span class="target-note">${name}</span>${t.offset < 0 ? icons.up : icons.down}${Math.round(Math.abs(t.offset))}`);
        target.dataset.tone = t.outOfRange ? 'warn' : 'idle';
      } else {
        drum.classList.remove('drum--reference');
        setText(target, '');
      }
      const label = entry?.pitch
        ? `${slotNames[slot]}: ${noteText(entry.pitch.midi, naming)}, ${formatCents(entry.pitch.cents)} cents${entry.target ? (slot === 2 + this.backend.params.reference.index() ? ', reference for the toms' : `, target ${noteText(entry.target.pitch.midi, naming)}, ${formatCents(-entry.target.offset)} cents to go`) : ''}`
        : `${slotNames[slot]}: not measured`;
      drum.setAttribute('aria-label', label);
    });
  }

  private renderLugs(state: State) {
    if (this.renderedLugCount !== this.lugCount()) this.buildRing();
    const { lugs } = state;
    this.lugs.forEach((button, index) => {
      const lug = lugs.items[index];
      const offset = button.querySelector<HTMLSpanElement>('.lug-offset')!;
      button.setAttribute('aria-current', String(index === lugs.current));
      if (!lug?.measured) {
        button.dataset.state = 'empty';
        setHtml(offset, '—');
        button.setAttribute('aria-label', `Lug ${index + 1}: not measured`);
        return;
      }
      const off = Math.abs(lug.cents) > evenCents;
      button.dataset.state = off ? 'off' : 'even';
      const arrow = !off ? '' : lug.cents < 0 ? icons.up : icons.down;
      setHtml(offset, `${arrow}${formatCents(lug.cents)}`);
      button.setAttribute(
        'aria-label',
        `Lug ${index + 1}: ${formatCents(lug.cents)} cents from the mean${off ? (lug.cents < 0 ? ', tighten' : ', loosen') : ', even'}`,
      );
    });

    const spread = document.getElementById('ring-spread');
    const verdict = document.getElementById('ring-verdict');
    if (!spread || !verdict) return;
    const measured = lugs.items.filter((l) => l.measured).length;
    if (measured < 2) {
      setHtml(spread, '—');
      setText(verdict, measured === 0 ? 'No lug measured yet' : 'Measure one more lug');
      verdict.dataset.tone = 'idle';
    } else {
      setHtml(spread, `${lugs.spread.toFixed(0)}<small> cents spread</small>`);
      const even = lugs.items.every((l) => !l.measured || Math.abs(l.cents) <= evenCents);
      setText(verdict, even ? 'Even all round' : 'Uneven: follow the arrows');
      verdict.dataset.tone = even ? 'idle' : 'warn';
    }
    setText(element('lug-hint'), 'Lug 1 at twelve o’clock, then clockwise');
  }

  // The needle is the only thing that moves continuously: a critically damped follow.
  private animate(time: number) {
    const dt = Math.min(0.1, (time - this.needleTime) / 1000);
    this.needleTime = time;
    if (this.scale) {
      const target = this.needleTarget;
      if (target === null) {
        this.scale.needle.style.visibility = 'hidden';
      } else {
        const clamped = Math.max(-this.scale.range, Math.min(this.scale.range, target));
        const follow = this.reducedMotion.matches ? 1 : 1 - Math.exp(-dt / 0.07);
        this.needleShown += (clamped - this.needleShown) * follow;
        const x = `${50 + (50 * this.needleShown) / this.scale.range}%`;
        const line = this.scale.needle.firstElementChild as SVGLineElement;
        line.setAttribute('x1', x);
        line.setAttribute('x2', x);
        this.scale.needle.style.visibility = 'visible';
      }
    }
    requestAnimationFrame((t) => this.animate(t));
  }
}
