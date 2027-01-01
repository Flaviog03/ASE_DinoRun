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
- **Pulsante Touch `Add Time` (`+10s`)**: attivo **esclusivamente nello stato `PLAY`**, con un tetto massimo di **60 secondi** di tempo rimanente (coerente con la formattazione compatta in Status Bar e per mantenere la sfida del countdown); al raggiungimento del cap vengono sommati nel contatore cumulativo solo i secondi effettivamente aggiunti. È disabilitato in `READY` (per evitare accumuli prima dell'avvio) e ignorato in `PAUSE` (Spec. 2).
- **Pulsante Touch `Stats` / `Back` e persistenza delle statistiche**: apribile sia in `READY` sia in `PLAY` (se aperto in `PLAY`, congela temporaneamente `TIMER1` e la scena finché non si torna indietro con `Back`, senza far perdere la partita; ignorato in `PAUSE` per Spec. 2). Mostra l'*all-time best score* e il *tempo totale aggiunto tramite touch panel*, entrambi cumulativi dall'accensione/reset hardware (sopravvivono al Game Over / `SVC_Handler`).
- **Macro `MOCK_SCHEDA` (calibrazione TouchPanel)**: definita in `mainTemplate/Source/sample.c` (`1` = simulatore, imposta la matrice tramite `calibrationConstants` e `setCalibrationMatrix()` saltando la calibrazione interattiva; `0` = scheda fisica con esecuzione completa di `TouchPanel_Calibrate()`).
- **Acquisizione input e polling TouchPanel non bloccante**:
  - Pulsanti `INT0`, `KEY1`, `KEY2`: rilevati via `EINT0..2` con debouncing nel `RIT` (50 ms) e riabilitazione sicura al rilascio (ripristino `PINSEL4`, azzeramento `EXTINT` e `NVIC_ClearPendingIRQ` prima di `NVIC_EnableIRQ`); le pressioni sono notificate al `main` come puri flag di evento `volatile`.
  - Joystick a 5 direzioni (`P1.25`–`P1.29`): polling nel `RIT` con edge detection e `NONE` come valore iniziale `0` dell'`enum`.
  - TouchPanel: il `RIT` alza ogni 50 ms il flag `flagTP`, mentre la lettura SPI (`Read_Ads7846()` + `getDisplayPoint()`) gira in *Thread mode* nel `main` con edge detection pressione/rilascio (`lastTouch`), evitando letture SPI dentro le ISR e ripetizioni multiple a dito premuto.
- **Lettura Potenziometro (ADC)**: campionamento a 12 bit avviato ogni 50 ms dal `RIT` (`ADC_start_conversion()`) con rilevazione diretta su variazione (`AD_current != AD_last`), secondo lo schema dei laboratori del corso; eventuale filtro/soglia anti-rimbalzo verrà aggiunto solo se in fase di test risultasse visibile oscillazione con la non-idealità simulata o fisica.
- **Generazione ostacoli con LFSR**: spaziatura pseudo-casuale con vincolo di distanza minima calcolata sulla velocità massima, così da garantire sempre spazio di atterraggio tra due ostacoli consecutivi (Spec. 3), e sospensione dello spawn durante la finestra del *Joystick Bonus* (Spec. 6).

### Allocazione periferiche, timer e priorità NVIC

Per mantenere una separazione netta tra grafica, temporizzazione di gioco, input e sintesi audio (e semplificare il debug tramite le finestre periferiche di Keil), le risorse hardware sono ripartite come segue:

| Periferica / Driver | Periodo / Frequenza | Priorità NVIC | Responsabilità |
| :--- | :--- | :---: | :--- |
| **`TIMER0`** (`PCLK = 25 MHz`) | `40 ms` (`0x000F4240`, 25 FPS) | **3** | Tick del **frame di gioco** (notifica al `main` l'aggiornamento di fisica, movimento ostacoli/sfondo, collisioni e rendering incrementale) |
| **`TIMER1`** (`PCLK = 25 MHz`) | `1 s` (`0x017D7840`) | **3** | Countdown del **tempo di gioco** (Spec. 7) e temporizzazione del **Joystick Bonus** (intervallo casuale + finestra 5 s, Spec. 6); in pausa viene congelato tramite `disable_timer(1)` |
| **`TIMER2`** (`PCLK = 25 MHz`, `PCONP` bit 22) | Variabile (`45 × f_nota`) | **0** *(massima)* | Sintesi **onda audio su DAC** (`P0.26` → `LPC_DAC->DACR`) tramite tabella sinusoidale da 45 campioni (`SinTab`) |
| **`TIMER3`** (`PCLK = 25 MHz`, `PCONP` bit 23) | Variabile (durata nota, `MCR = 7` *one-shot*) | **1** | **Durata / sequenziatore SFX**: si arresta automaticamente in hardware al match (`I + R + S` su `MR0`), mentre la ISR spegne `TIMER2` o avvia la nota successiva dell'effetto sonoro |
| **`RIT`** (`CCLK = 100 MHz`) | `50 ms` (`0x004C4B40`) | **3** | **Debouncing** pulsanti (`INT0`, `KEY1`, `KEY2`), polling **Joystick** (`P1.25`–`P1.29`) con edge detection, trigger **ADC** (`ADC_start_conversion()`), notifica tick polling **TouchPanel** (`flagTP`) |
| **`EINT0` / `EINT1` / `EINT2`** (`P2.10`–`P2.12`) | Fronte di discesa | **2** | Rilevamento istantaneo pressione `INT0` (Start), `KEY1` (Pausa), `KEY2` (Salto / Doppio Salto) e avvio del debouncing tramite `RIT` |
| **`ADC`** (`P1.31` / `AD0.5`) | Avviato da `RIT` ogni 50 ms | **2** | Campionamento **potenziometro** (12 bit) per variare in tempo reale la velocità di gioco (Spec. 5) |
| **`SVC`** (`SVC_Handler`) | Su evento Game Over | Default *(da Thread mode)* | Confronto/aggiornamento *all-time best score* e reset completo allo stato `Ready` (Spec. 12) |

### Gestione riproduzione audio

Lo speaker (DAC `AOUT` su `P0.26`) è dedicato esclusivamente alla riproduzione degli **effetti sonori (SFX)** legati agli eventi di gioco (salto, doppio salto, ostacolo superato, esito del *Joystick Bonus*, aggiunta tempo, collisione/fine partita). Per mantenere il codice pulito e privo di suoni spuri, la gestione è separata su tre livelli:

1. **`IRQ_button.c` e `IRQ_RIT.c` (solo acquisizione input)**: gestiscono esclusivamente il debouncing dei pulsanti (`INT0`, `KEY1`, `KEY2`), il polling del joystick e l'avvio delle conversioni ADC (`ADC_start_conversion()`), notificando gli eventi tramite flag senza invocare `playNote()` né contenere logica di gioco. In questo modo si evitano effetti sonori "fantasma" su input non validi (es. pressione di `KEY2` in pausa, in stato `Ready` o dopo aver già esaurito i 2 salti in aria).
2. **Logica di gioco nel `main` (trigger degli SFX)**: l'effetto sonoro viene avviato nel punto esatto in cui un'azione o un evento viene effettivamente validato dalla macchina a stati del gioco (chiamando `playNote()` per effetti a nota singola oppure affidando al modulo `music` una breve sequenza di 2–3 note).
3. **`TIMER2_IRQHandler` e `TIMER3_IRQHandler` (riproduzione in background)**: `TIMER2` (priorità NVIC massima, periodico con `MCR = 3`) invia i campioni sinusoidali al DAC, mentre `TIMER3` è configurato in modalità **one-shot hardware (`MCR = 7`: Interrupt + Reset + Stop su `MR0`)** per scandire la durata della nota. Al match, `TIMER3` si ferma autonomamente azzerando `TCR[0]` (così `isNotePlaying()` rileva subito il termine) e `TIMER3_IRQHandler` spegne `TIMER2` oppure avvia la nota successiva dell'effetto sonoro. La riproduzione resta quindi completamente non bloccante e disaccoppiata da `RIT_IRQHandler`.

### Rendering GLCD, primitive ottimizzate e rappresentazione degli sprite

Per ottenere un aggiornamento fluido a 25 FPS senza flickering e senza consumare la RAM del microcontrollore (`32 KB`), il sottosistema grafico in `GLCD.c` adotta tre scelte mirate:

1. **Scrittura a scanline in GRAM (`0x0022`) con clipping**: invece di invocare `LCD_SetPoint` pixel per pixel (che ripete tre `LCD_WriteIndex` con `wait_delay(22)` per ogni punto), `drawClippedRectangle` sfrutta l'auto-incremento orizzontale del controller TFT (`DISP_ORIENTATION == 0`): imposta `LCD_SetCursor` + `LCD_WriteIndex(0x0022)` **una sola volta per riga** e trasmette i pixel della riga in sequenza con `LCD_WriteData`. Il clipping su coordinate con segno (`int16_t`) protegge sempre i limiti `[0, MAX_X) × [0, MAX_Y)` quando gli ostacoli entrano o escono dai bordi; `rectangularFrame` è realizzato come wrapper leggero che delega i 4 lati a `drawClippedRectangle`.
2. **Sprite come array 1D piatti di indici + palette RGB565**: ogni sprite è rappresentato da un array piatto `const uint8_t *` (indicizzato via `r * W + c`) abbinato a una palette `const uint16_t *` RGB565. Questa scelta offre tre vantaggi:
   - **Riuso completo**: un'unica funzione di disegno (`drawOnScreen`) gestisce sprite di qualsiasi dimensione (Grinch, ostacoli bassi/alti, elementi di sfondo), supportando fattore di scala e clipping.
   - **Metà occupazione di memoria** (`1 byte` per pixel invece di `2 byte` RGB565) e pixel-art direttamente leggibile nel sorgente.
   - **Allocazione in Flash (`const`)**: sprite e palette risiedono nei `512 KB` di Flash dell'LPC1768 lasciando libera la RAM (`32 KB`).
3. **Modalità opaca veloce e trasparenza su indice `0`**: `drawOnScreen` supporta sia lo streaming continuo dell'intera riga (modalità opaca) sia la trasparenza sui pixel con indice `0`, riposizionando il cursore GRAM solo all'inizio di ciascun segmento contiguo di pixel visibili per evitare di sovrascrivere lo sfondo o gli elementi adiacenti (es. il Grinch che salta davanti a nuvole/fiocchi o sopra la punta di un ostacolo).
4. **Macro `PRESTAZIONI`**: definita in `UI/ui.h` per attivare/disattivare gli effetti di nevicata dinamica durante la corsa qualora servisse alleggerire il carico grafico su scheda fisica, mantenendo sempre la schermata iniziale decorata.

## Compilazione ed Esecuzione (Keil µVision)

1. Aprire il progetto `mainTemplate/sample.uvprojx` in Keil µVision.
2. Scegliere il target:
   - **`SW_DEBUG`**: per sviluppo e debug sull'emulatore LandTiger (`SIMULATOR` definito).
   - **`LandTiger_LPC1768 (release)`**: per il build e il test finale sulla **scheda fisica LandTiger** (impostare `MOCK_SCHEDA` a `0`).

## Stato di avanzamento (Milestone)

- [x] **Milestone 0** — Setup repository Git, `.gitignore`, `README.md` e template Keil pulito
- [x] **Milestone 1** — Integrazione e verifica layer driver hardware (`TIMER0..3`, `RIT`, `button_EXINT`, `joystick` 5 direzioni, `ADC`, `DAC/music`, `TouchPanel` + `MOCK_SCHEDA`)
- [x] **Milestone 2** — Infrastruttura grafica GLCD (primitive/sprite Grinch) e layout UI (`Ready`, Status Bar, pulsanti touch `Add Time`/`Stats`)
- [ ] **Milestone 3** — Core gameplay (fisica salto/doppio salto, LFSR ostacoli bassi/alti, velocità potenziometro, countdown `TIMER1`, scoring)
- [ ] **Milestone 4** — Joystick Bonus (5s), collisioni, Game Over tramite `SVC_Handler` e sequenziatore SFX completi
- [ ] **Milestone 5** — Test su scheda fisica LandTiger (`release`), `setup.pdf`, video 4 min e consegna `extrapoints.zip`

## Struttura della Repository

```text
Lab12_extrapoints/
├── mainTemplate/          # Progetto Keil uVision pulito (pronto per la consegna)
├── README.md              # Documentazione del progetto e scelte implementative
├── AI_USAGE_LOG.txt       # Registro trasparente dell'uso dell'AI
└── .gitignore             # Esclusione artefatti di build Keil, video e archivi di consegna
```
