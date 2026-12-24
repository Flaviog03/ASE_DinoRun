# Dinosaur Game — Grinch Christmas Edition (LandTiger LPC1768)

Implementazione del **Dinosaur Game** (Extra Points — *Architetture dei Sistemi di Elaborazione*) per scheda **LandTiger (NXP LPC1768)** in **Keil µVision**, con tema grafico natalizio ispirato al **Grinch**.

## Panoramica e Controlli Hardware

| Periferica | Controllo | Funzione |
| :--- | :--- | :--- |
| **INT0** (`P2.10` / `EINT0`) | Pulsante | Avvia la partita dallo stato *Ready* (Spec. 1) |
| **KEY1** (`P2.11` / `EINT1`) | Pulsante | Mette in pausa / riprende la partita (Spec. 2) |
| **KEY2** (`P2.12` / `EINT2`) | Pulsante | Salto singolo e doppio salto in volo, max 2 salti prima dell'atterraggio (Spec. 4) |
| **Potenziometro** (`P1.31` / `AD0.5`) | Analogico (ADC) | Regola in tempo reale la velocità di scorrimento di ostacoli e sfondo (Spec. 5) |
| **Joystick** (`P1.25`–`P1.29`) | 5 direzioni | Risponde al *Joystick Bonus* entro 5s per incrementare il moltiplicatore fino a `x3` (Spec. 6) |
| **Touch Panel** (`SSP1` / ADS7846) | Pulsanti su LCD | **Add Time** (`+10s`) e **Stats** (best score + tempo totale aggiunto) (Spec. 8) |
| **Speaker** (`P0.26` / DAC `AOUT`) | Audio | Effetti sonori di gioco (Spec. 10) |

## Architettura del Sistema

- **Modello Event-Driven (ISR leggere + Main Loop in `WFI`)**:
  - Le ISR (`EINT0..2`, `RIT`, `ADC`, `TIMER0`, `TIMER1`) restano brevi e non bloccanti, limitandosi a gestire debouncing/campionamento e a notificare eventi al ciclo principale.
  - Il rendering incrementale sul GLCD (`240 × 320` portrait) e la logica di gioco girano in *Thread mode*, evitando conflitti sul bus SPI/GLCD e garantendo l'esecuzione sicura dell'istruzione **`SVC`** al Game Over (Spec. 12).
  - La sintesi audio su DAC (`TIMER2` a priorità massima + `TIMER3` per la durata delle note) resta separata dal rendering grafico.

## Scelte implementative

- **Tema grafico (*Grinch Christmas Edition*)**: personaggio principale a tema Grinch (animazione di corsa e salto), ostacoli bassi superabili con salto singolo (es. pacco regalo), ostacoli alti superabili esclusivamente con doppio salto (es. albero di Natale alto) e sfondo invernale scorrevole sincronizzato con la velocità del potenziometro.
- **Pulsante Touch `Add Time` (`+10s`)**: attivo **esclusivamente nello stato `Playing`**. È disabilitato nello stato `Ready` (per evitare accumuli di tempo prima dell'inizio della partita) e ignorato nello stato `Paused` (in conformità con la Spec. 2, che richiede di ignorare ogni input eccetto `KEY1` in pausa).
- **Pulsante Touch `Stats` e persistenza delle statistiche**: mostra l'*all-time best score* e il *tempo totale aggiunto tramite touch panel*, entrambi mantenuti cumulativamente in RAM per tutta la durata della sessione dall'accensione/reset hardware (sopravvivono al Game Over gestito dall'`SVC_Handler`). In stato `Paused` il touch è ignorato (Spec. 2).
- **Macro `MOCK_SCHEDA` (calibrazione TouchPanel)**: definita in `mainTemplate/Source/sample.c` (`1` = simulatore con parametri di calibrazione pre-acquisiti per saltare la calibrazione ad ogni avvio di debug; `0` = scheda fisica con esecuzione completa di `TouchPanel_Calibrate()`).
- **Filtro anti-rumore Potenziometro**: lettura ADC filtrata con soglia/isteresi per compensare la non-idealità del potenziometro sull'emulatore e sulla scheda fisica.
- **Generazione ostacoli con LFSR**: spaziatura pseudo-casuale con vincolo di distanza minima calcolata sulla velocità massima, così da garantire sempre spazio di atterraggio tra due ostacoli consecutivi (Spec. 3), e sospensione dello spawn durante la finestra del *Joystick Bonus* (Spec. 6).

### Gestione riproduzione audio

Lo speaker (DAC `AOUT` su `P0.26`) è dedicato esclusivamente alla riproduzione degli **effetti sonori (SFX)** legati agli eventi di gioco (salto, doppio salto, ostacolo superato, esito del *Joystick Bonus*, aggiunta tempo, collisione/fine partita). Per mantenere il codice pulito e privo di suoni spuri, la gestione è separata su tre livelli:

1. **`IRQ_button.c` e `IRQ_RIT.c` (solo acquisizione input)**: gestiscono esclusivamente il debouncing dei pulsanti (`INT0`, `KEY1`, `KEY2`), il polling del joystick e l'avvio delle conversioni ADC (`ADC_start_conversion()`), notificando gli eventi tramite flag senza invocare `playNote()` né contenere logica di gioco. In questo modo si evitano effetti sonori "fantasma" su input non validi (es. pressione di `KEY2` in pausa, in stato `Ready` o dopo aver già esaurito i 2 salti in aria).
2. **Logica di gioco nel `main` (trigger degli SFX)**: l'effetto sonoro viene avviato nel punto esatto in cui un'azione o un evento viene effettivamente validato dalla macchina a stati del gioco (chiamando `playNote()` per effetti a nota singola oppure affidando al modulo `music` una breve sequenza di 2–3 note).
3. **`TIMER2_IRQHandler` e `TIMER3_IRQHandler` (riproduzione in background)**: `TIMER2` (priorità NVIC massima) invia i campioni sinusoidali al DAC, mentre `TIMER3` scandisce la durata della nota e, al termine, spegne i timer audio o avanza automaticamente alla nota successiva dell'effetto sonoro. La riproduzione resta quindi completamente non bloccante e disaccoppiata da `RIT_IRQHandler`.

## Compilazione ed Esecuzione (Keil µVision)

1. Aprire il progetto `mainTemplate/sample.uvprojx` in Keil µVision.
2. Scegliere il target:
   - **`SW_DEBUG`**: per sviluppo e debug sull'emulatore LandTiger (`SIMULATOR` definito).
   - **`LandTiger_LPC1768 (release)`**: per il build e il test finale sulla **scheda fisica LandTiger** (impostare `MOCK_SCHEDA` a `0`).

## Struttura della Repository

```text
Lab12_extrapoints/
├── mainTemplate/          # Progetto Keil uVision pulito (pronto per la consegna)
├── README.md              # Documentazione del progetto e scelte implementative
├── AI_USAGE_LOG.txt       # Registro trasparente dell'uso dell'AI
└── .gitignore             # Esclusione artefatti di build Keil, video e archivi di consegna
```
