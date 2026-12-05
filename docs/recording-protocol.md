# Protocollo di registrazione

Serve a verificare il motore su colpi veri e a calibrare i preset. I file vanno in `recordings/`, che resta fuori da git.

## Setup

- **Interfaccia:** 48 kHz, 24 bit. Air disattivato. Guadagno con picchi intorno a −12 dBFS, mai in clip. Phantom solo per microfoni a condensatore.
- **Microfono:** dinamico se disponibile, 3–5 cm sopra la pelle e 3–5 cm dentro il cerchio, puntato sulla pelle. Stessa posizione per tutte le take; annotala.
- **Sala:** nessun'altra sorgente sonora. Prima take: 10 s di silenzio (rumore di fondo).
- **Tamburo:** pelle opposta smorzata (tamburo appoggiato su un asciugamano o mano leggera), come quando si accorda una pelle alla volta. Cassa senza cuscino durante le misure.
- **Colpi:** medio-leggeri e costanti, a circa 0,7 s l'uno dall'altro. Per i tiranti, a 3–5 cm dal bordo davanti a ogni tirante; per la fondamentale, al centro.

## Take

| Take | Tamburo | Pelle | Posizione | Colpi |
|---|---|---|---|---|
| T1 | tom 10" | battente | centro | 10 |
| T2 | tom 10" | battente | ogni tirante, in senso orario (annota il n. 1) | 5 per tirante |
| T3 | tom 10" | risonante | centro, poi ogni tirante | 10 + 5 per tirante |
| T4 | cassa 18" | battente | centro | 10 |
| T5 | cassa 18" | battente | ogni tirante | 5 per tirante |
| T6 | tom 10" | battente | come T2, con un tirante allentato di 1/8 di giro (annota quale) | 5 per tirante |
| T7 | tom 10" | entrambe libere | centro | 10 |
| T8 | tom 10" | battente | centro: piano, medio, forte | 5 per forza |

Nomi dei file: `AAAAMMGG_tamburo_pelle_posizione_take.wav`, es. `20261110_tom10_batt_lug3_t1.wav`. Note e tensioni in `recordings/README.md`.

## Analisi

```
build/release/tools/analyze_wav recordings/<file>.wav --drum tom --csv recordings/<file>.csv
build/release/tools/analyze_wav recordings/<file>.wav --drum tom --mode lugs --lugs 6 --strikes-per-lug 5
```

`--drum` accetta `kick`, `snare`, `tom`, `floor`. Per ogni colpo stampa frequenza, nota, cent, confidenza, livello e i picchi più forti dello spettro; alla fine mediana e dispersione. In modalità tiranti stampa lo scarto di ogni tirante dalla media.

## Riferimento indipendente

Sugli stessi file, leggi la frequenza del picco in Sonic Visualiser (spettro) o con un accordatore da telefono, e annota i valori in `recordings/reference.csv`.
