# DrumTuna

Accordatore per pelli di batteria: plugin VST3/AU e app Standalone per macOS.
Piano completo e stato di avanzamento: [roadmap.md](roadmap.md).

## Chi è Andrea e come si lavora

- Andrea: laurea magistrale in Informatica (Computer Vision), cloud consultant. Forte in programmazione, nuovo a plugin audio e JUCE.
- Parlare in italiano, in modo diretto, conciso e tecnicamente preciso.
- Spiegare i concetti plugin/DSP quando compaiono per la prima volta.
- Lavorare a piccoli step, senza scrivere più codice di quello che serve allo step corrente.
- Dopo ogni step: dire cosa è stato fatto e cosa va eseguito o verificato, poi fermarsi e aspettare l'"ok".
- **Mai eseguire comandi git.** Tutte le operazioni git le fa Andrea. Ai punti di commit, proporre messaggio e comandi esatti.
- **Aggiornare sempre `roadmap.md`:** spuntare `[x]` ogni microstep nella stessa risposta in cui è completato. I microstep a metà restano `[ ]` con nota *(parziale: …)*.
- Non toccare i file esistenti senza motivo: lo stato attuale può contenere scelte di Andrea (es. `roadmap.md` è in `.gitignore`).

## Progetto

Un tuner da chitarra funziona male sulla batteria: il colpo è corto, ha un attacco rumoroso e armoniche non intonate. Il plugin va sul canale di un tom, rullante o grancassa in un DAW, oppure gira come app Standalone con l'ingresso di un'interfaccia audio.

Setup di prova: Focusrite Scarlett 16i16 (4a gen), batteria DrumCraft Series 6 (grancassa 18"x14", tom 10"x07"), sala prove 3x3 m.

Funzioni da costruire:
1. Rilevamento del colpo (onset) e calcolo della fondamentale, con nota e cent di scarto.
2. Media di più colpi consecutivi, per un valore stabile.
3. Modalità per tirante: scarto di ogni tirante rispetto alla media, in Hz e cent, per una tensione uniforme.
4. Preset per tom, rullante e grancassa, con intervalli di frequenza indicativi da verificare sperimentalmente.
5. Note target per i tom, per ottenere intervalli musicali tra un tom e l'altro.
6. Interfaccia pulita e professionale: display grande, indicatore ad ago, anello dei tiranti.

## Decisioni

- Formati: VST3, AU (solo macOS), Standalone. L'audio passa inalterato, latenza 0.
- Motore di analisi: libreria C++ header-only, senza dipendenze da JUCE, testabile da riga di comando con segnali sintetici.
- Il thread audio copia solo campioni in un buffer lock-free; FFT e analisi girano in un thread separato.
- Le membrane hanno modi non armonici: niente metodi per strumenti armonici (es. Harmonic Product Spectrum). FFT lunga con zero-padding e interpolazione parabolica del picco, su una finestra dopo l'attacco.
- Validazione: prima segnali sintetici (più modi, rumore, glide), poi registrazioni reali di Andrea.
- UI: impeccable usato al massimo.
- Vendita futura: licenza non decisa. JUCE è AGPLv3 o commerciale. Niente dipendenze con licenze incompatibili con uno dei due casi.

Raccomandazioni applicate, conferma di Andrea ancora da ricevere:
- **D1:** JUCE 9.0.4 (alternativa: 8.0.16-security).
- **D2:** UI web (HTML/CSS/TypeScript) dentro `juce::WebBrowserComponent` (alternativa: UI nativa JUCE).

## Regole

- **Licenze:** solo permissive nel prodotto (MIT, BSD, ISC, zlib, Apache-2.0, BSL; font OFL). Vietate FFTW, aubio, Essentia, Rubber Band e ogni libreria GPL o LGPL linkata. Annotare ogni dipendenza in `THIRD_PARTY.md` prima di usarla.
- **Thread audio:** in `processBlock` niente allocazioni, lock, I/O, log, chiamate bloccanti o eccezioni. Solo copia nel ring buffer.
- **Engine:** C++20, header-only, namespace `drumtuna`. Parametri in secondi e Hz, mai in campioni. Deterministico. Nessuna allocazione per colpo dopo `prepare()`.
- **Warning severi:** collegare `drumtuna_warnings` solo ai nostri target.
- **Commit:** Conventional Commits, un commit per step concluso. Niente file LICENSE finché la licenza non è decisa.
- **Registrazioni audio:** fuori da git (`recordings/`).

## Comandi

```
cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure
```

Preset disponibili: `dev` (Debug, `build/dev`) e `release` (Release, `build/release`).

## Ambiente (rilevato il 2026-11-02)

- macOS 27.2, arm64.
- Xcode 27.2 (SDK 27.2), Apple clang 21.0.0.
- CMake 4.4.5, Ninja 1.13.2, Homebrew 7.0.8.
- Node 26.13.0, npm 11.20.0.
- Focusrite Control 2 installato.
