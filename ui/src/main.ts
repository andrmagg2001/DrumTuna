import './styles.css';

import { App } from './app';
import { createJuceBackend, isInPlugin } from './bridge';
import { createMockBackend, scenarios, type Scenario } from './mock';

const query = new URLSearchParams(location.search);
const inPlugin = isInPlugin();
const requested = query.get('demo') as Scenario | null;
const scenario: Scenario = requested && scenarios.includes(requested) ? requested : 'live';
const backend = inPlugin ? createJuceBackend() : createMockBackend(scenario);

// The live demo on a phone held upright: lay the page out at the plugin's minimum width, 640 px, and let
// the browser scale it down to fit. The plugin window never gets narrower than that.
if (!inPlugin && matchMedia('(max-width: 639px)').matches) {
  document.querySelector('meta[name="viewport"]')?.setAttribute('content', 'width=640');
}

const app = new App(backend);
backend.onState((state) => app.update(state));
// Inside the plugin this call also tells the editor the page is ready for events.
backend.getState().then((state) => app.update(state));

// In a browser, outside the plugin: a strip along the bottom that says the strikes are simulated, switches
// between situations and leads back to the project. A bare ?demo= link (screenshots) leaves it out.
if (!inPlugin && (!requested || query.has('bar'))) {
  const labels: Record<Scenario, string> = {
    live: 'Strikes coming in',
    first: 'Before the first strike',
    clip: 'Clipping input',
    quiet: 'No input',
    strike: 'Settled reading',
    lugs: 'Lug by lug',
  };
  const bar = document.createElement('div');
  bar.className = 'demo-bar';
  bar.setAttribute('role', 'region');
  bar.setAttribute('aria-label', 'Live demo');

  const title = document.createElement('span');
  title.className = 'caps';
  title.textContent = 'Live demo';
  const note = document.createElement('span');
  note.className = 'demo-bar-note';
  note.textContent = 'Simulated strikes. In your DAW, DrumTuna listens to the real drum.';

  const picker = document.createElement('select');
  picker.className = 'select';
  picker.setAttribute('aria-label', 'Simulated situation');
  for (const name of scenarios) picker.add(new Option(labels[name], name));
  picker.value = scenario;
  picker.onchange = () => {
    location.search = `?demo=${picker.value}&bar`;
  };

  const link = document.createElement('a');
  link.className = 'text-button text-button--primary';
  link.href = 'https://github.com/andrmagg2001/DrumTuna';
  link.target = '_top';
  link.textContent = 'Get DrumTuna';

  bar.append(title, note, picker, link);
  document.body.append(bar);
  document.body.classList.add('has-demo-bar');
}
