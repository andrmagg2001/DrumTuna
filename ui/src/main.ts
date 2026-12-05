import './styles.css';

import { App } from './app';
import { createJuceBackend, isInPlugin } from './bridge';
import { createMockBackend, scenarios, type Scenario } from './mock';

const query = new URLSearchParams(location.search);
const inPlugin = isInPlugin();
const requested = query.get('demo') as Scenario | null;
const scenario: Scenario = requested && scenarios.includes(requested) ? requested : 'live';
const backend = inPlugin ? createJuceBackend() : createMockBackend(scenario);

const app = new App(backend);
backend.onState((state) => app.update(state));
// Inside the plugin this call also tells the editor the page is ready for events.
backend.getState().then((state) => app.update(state));

// In a browser, outside the plugin: a switch between simulated situations.
if (!inPlugin && !requested) {
  const picker = document.createElement('select');
  picker.className = 'select';
  picker.setAttribute('aria-label', 'Simulated situation');
  picker.style.cssText = 'position:fixed;left:12px;bottom:12px;z-index:10';
  for (const name of scenarios) picker.add(new Option(`Simulation: ${name}`, name));
  picker.onchange = () => {
    location.search = `?demo=${picker.value}`;
  };
  document.body.append(picker);
}
