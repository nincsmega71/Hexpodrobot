# Szervópanel (lánc-modul)

A gyári szervóelektronika helyére kerülő panel: **CH32V003F4U6** (QFN-20, 3 × 3 mm), **DRV8876RGT** (VQFN-16) H-híd beépített árammérő kimenettel, egy 3,3 V-os LDO és egy RGB állapot-LED. Tervezett méret kb. 18 × 30 mm, kétoldalas, a DS3218 és az MG996R házába is befér. A motor, a hajtómű és a potméter marad.

Minden modul egyforma, ugyanazt a firmware-t futtatja, és a [lánc-protokoll](lanc-protokoll.md) szerint kommunikál. A teljes kapcsolási rajz: [hardware/servo-board](../hardware/servo-board).

![Szervópanel blokkvázlata](img/szervopanel-blokk.svg)

## Alkatrészek

| Pozíció | Alkatrész | Feladat |
|---|---|---|
| U1 | CH32V003F4U6 (QFN-20) | 48 MHz RISC-V, 16 KB flash, 2 KB RAM, 10 bites ADC |
| U2 | DRV8876RGT (VQFN-16, 3 × 3 mm) | H-híd, 4,5–37 V, 3,5 A csúcs, IPROPI áramtükör-kimenet |
| U3 | HT7533-1 (SOT-89) | Logikai táp a 2S akkuról, Vin max. 30 V, 100 mA |
| D2 | RGB LED, közös anód, kb. 1,6 × 1,5 mm | Állapotjelzés színkóddal |
| R9, R13, R14 | 220 Ω / 47 Ω / 33 Ω | Piros / zöld / kék LED-ellenállás 3,3 V-ról (a LED nyitófeszültségéhez hangolni) |
| R5, R12 | 100 Ω | Soros ellenállás a DATA BE és DATA KI vonalon |
| D1, D3 | PESD3V3S1BB (vagy hasonló) | ESD-védelem a két adatvonalon |
| R1 | 1 kΩ 1% | IPROPI → 1 V/A az ADC-nek |
| R2, R3 | 100 kΩ / 33 kΩ | Akkufeszültség-osztó, 8,4 V → 2,08 V |
| R4 + C8 | 1 kΩ + 100 nF | Potméter-csúszka RC szűrője |
| R6, R7 | 10 kΩ / 33 kΩ 1% | VREF ≈ 2,53 V → hardveres áramkorlát ≈ 2,5 A |
| R8, R10, R11 | 10 kΩ | NRST, NTC, nFAULT felhúzó |
| C1–C9 | lásd [alkatrészlista](../hardware/servo-board) | Táp- és jelszűrés |
| J1 | 4 forrpad: VBAT, GND, VISSZA, DATA BE | Bemenő kábel (az előző modultól) |
| J6 | 4 forrpad: VBAT, GND, VISSZA, DATA KI | Kimenő kábel (a következő modulhoz) |
| J2, J3 | forrpadok | Motor, potméter |
| J4 | 3 pad: 3V3, SWIO, GND | Programozás WCH-LinkE-vel |
| J5 | 2 pad (opcionális) | NTC a motoron |

DRV8876 bekötés: **PMODE = GND (PH/EN mód)**, **IMODE = GND** (fix kikapcsolási idő, automatikus újraindítás), EN = PWM, PH = irány, nSLEEP és nFAULT a mikrokontrollerre. Az IPROPI-erősítés 1000 µA/A (TI adatlap), 1 kΩ-mal 1 V/A.

## Lábkiosztás (CH32V003F4U6)

| Port | QFN-20 láb | Funkció | Bekötés |
|---|---|---|---|
| PD6 | 20 | USART1_RX, belső felhúzó | DATA BE (R5, D1) |
| PD5 | 19 | USART1_TX | DATA KI (R12, D3) |
| PD1 | 15 | SWIO | Programozó pad |
| PD7 | 1 | NRST | R8 felhúzó |
| PC3 | 10 | TIM1_CH3 PWM, 20 kHz | DRV8876 EN/IN1 |
| PC2 | 9 | GPIO kimenet | DRV8876 PH/IN2 (irány) |
| PC0 | 7 | GPIO kimenet | DRV8876 nSLEEP |
| PC1 | 8 | GPIO bemenet | DRV8876 nFAULT |
| PC5 | 12 | GPIO kimenet | LED piros (R9) |
| PD4 | 18 | TIM2_CH1 PWM, 1 kHz | LED zöld (R13), pulzáláshoz |
| PC6 | 13 | GPIO kimenet | LED kék (R14) |
| PA2 | 3 | ADC CH0 | Potméter csúszka |
| PA1 | 2 | ADC CH1 | IPROPI (motoráram) |
| PC4 | 11 | ADC CH2 | Akkufeszültség-osztó |
| PD2 | 16 | ADC CH3 | NTC (opcionális) |
| PD0, PD3, PC7 | 5, 17, 14 | szabad | – |

## Kábelezés

- A modulok között 4 eres kábel fut: VBAT, GND, VISSZA, DATA. A panelen forrpadok vannak, a csatlakozók a kábelvégeken ülnek.
- A VISSZA ér a modulon csak átmegy.
- **Lezáró:** az utolsó modul KI csatlakozóján a 3. (VISSZA) és 4. (DATA) ér össze van kötve. Biztonságos megoldás egy kulcsos csatlakozóház, benne egy vezetékhurok.
- Csatlakozó legalább 5 A-es legyen (pl. Molex Micro-Fit 3.0, 2 × 2), mert az első modulon a mögötte lévő szervók árama is átfolyik.
- **Vezérlő oldal:** ESP32-S3 TX (GPIO17) → 100 Ω → az első modul DATA BE ere; RX (GPIO18) ← VISSZA ér. A korábbi busz-puffer (74LVC1G126) már nem kell.
- Láncok: az ESP32-S3-nak 3 UART-ja van, így 3 lánc kényelmes (pl. 2–2 láb lánconként, a héj a harmadikon). A mostani HexMaster egy láncot kezel.

## Bekötési megjegyzések

- A potméter két vége 3,3 V-ra és GND-re kerül. Így az ADC referenciája és a potméter ugyanarról a tápról megy, és a tápingadozás kiesik a mérésből.
- A 10 bites ADC 16-szoros túlmintavételezéssel kb. 12 bit effektív felbontást ad. 270°-os potméterre ez kb. 0,07° lépés.
- A motoráram hurka (VBAT → C1 → DRV8876 → motor → GND) legyen rövid és széles, és ne fusson az ADC-jelek alatt.
- A DRV8876 hűtőpadja alá 4 db Ø0,2 mm-es via kerüljön a GND-plánhoz (TI ajánlás).
- A VBAT a nyers 2S akkufeszültség (6,0–8,4 V). Gyári elektronikájú szervót soha ne köss erre a láncra.
