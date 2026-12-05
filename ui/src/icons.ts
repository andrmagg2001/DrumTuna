// Icons drawn for this interface: 20 x 20 grid, 1.75 stroke, round caps and joins.

const icon = (body: string, label = '') =>
  `<svg class="icon" viewBox="0 0 20 20" width="20" height="20" fill="none" stroke="currentColor" stroke-width="1.75" stroke-linecap="round" stroke-linejoin="round" ${label ? `role="img" aria-label="${label}"` : 'aria-hidden="true"'}>${body}</svg>`;

export const icons = {
  settings: icon(
    '<path d="M3 5.5h8M14.5 5.5H17M3 14.5h2.5M9 14.5h8"/><circle cx="12.75" cy="5.5" r="1.75"/><circle cx="7.25" cy="14.5" r="1.75"/>',
  ),
  close: icon('<path d="M5 5l10 10M15 5L5 15"/>'),
  restart: icon('<path d="M4.5 10a5.5 5.5 0 1 0 1.6-3.9"/><path d="M4.5 3.5v3h3"/>'),
  up: icon('<path d="M10 15.5v-11M5.5 9L10 4.5 14.5 9"/>'),
  down: icon('<path d="M10 4.5v11M5.5 11L10 15.5 14.5 11"/>'),
  minus: icon('<path d="M5 10h10"/>'),
  plus: icon('<path d="M5 10h10M10 5v10"/>'),
  erase: icon('<path d="M4 6h12M8 6V4.5h4V6M6 6l.8 9.5h6.4L14 6"/>'),
};

// The sharp sign, drawn to sit with the heavy note letter (Archivo lacks U+266F).
export const sharpGlyph =
  '<svg class="sharp" viewBox="0 0 56 100" aria-hidden="true"><path fill="currentColor" d="M16 6h7v88h-7zM33 6h7v88h-7z"/><path fill="currentColor" d="M4 34.5l48-11v12l-48 11zM4 66.5l48-11v12l-48 11z"/></svg>';

// A loop of red grease pencil, as an engineer circles the channel being worked on.
export const pencilLoop =
  '<svg class="pencil" viewBox="0 0 100 100" preserveAspectRatio="none" aria-hidden="true"><path d="M53 5.5C78 4 96.5 22 95.5 50.5 94.6 77.5 74.5 96 48.5 95 22 94 4.5 74.5 5 48.5 5.6 23.5 25 6.5 51.5 6.8 61 7 69 10 75.5 15.5"/></svg>';
