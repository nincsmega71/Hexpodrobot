# Lánc-kiegészítő modul (gyári szervóhoz)

A gyári szervó elektronikája változatlan marad, mert abban már benne van a teljes szabályzás (motorvezérlő, H-híd, potméteres visszacsatolás). A modul csak kiegészíti:

- **parancs:** szervóimpulzust ad a gyári jelbemenetre,
- **visszajelzés:** a gyári potméter csúszkájáról méri a valódi pozíciót, és egy söntön a szervó áramát,
- **lánc:** a [lánc-protokoll](lanc-protokoll.md) szerint kommunikál, egyforma modulokkal és firmware-rel,
- **állapot:** RGB LED-del jelez.

Fő alkatrészek: **CH32V003F4U6** (QFN-20, beépített műveleti erősítővel), **HT7533-1** LDO, sönt, RGB LED. Motorvezérlő IC nem kell. A panel kicsi, a szervóra vagy mellé is felszerelhető. A szervó belsejéből csak egy vezeték jön ki, a potméter csúszkájáról. A teljes kapcsolási rajz: [hardware/servo-board](../hardware/servo-board).

![Kiegészítő modul blokkvázlata](img/szervopanel-blokk.svg)

## Alkatrészek

| Pozíció | Alkatrész | Feladat |
|---|---|---|
| U1 | CH32V003F4U6 (QFN-20) | Lánc, szervóimpulzus, ADC, belső műveleti erősítő az árammérőhöz |
| U3 | HT7533-1 (SOT-89) | 3,3 V a szervótápról, Vin max. 30 V |
| R18 | 0,05 Ω 1%, 1206 | Sönt a szervó GND-vezetékében |
| R15, R16 | 100 kΩ / 10 kΩ 1% | Erősítés 11 → 0,55 V/A (kb. 6 A-ig mér) |
| R17 + C10 | 1 kΩ + 100 nF | Az áramjel RC szűrője |
| R4, R19 + C8 | 100 kΩ / 100 kΩ + 100 nF | Potméter-csúszka osztó (max. ~6,6 V) és szűrő |
| R2, R3 + C9 | 100 kΩ / 47 kΩ + 100 nF | Szervótáp-mérés (6,5 V → 2,08 V) |
| R20 | 220 Ω | Soros ellenállás a szervójel kimeneten |
| D2 + R9, R13, R14 | RGB LED, közös anód + 220 / 47 / 33 Ω | Állapotjelzés |
| R5, R12 + D1, D3 | 100 Ω + PESD3V3S1BB | DATA BE / KI soros ellenállás és ESD-védelem |
| C1–C5 | lásd [alkatrészlista](../hardware/servo-board) | Táp szűrése |
| J1 / J6 | 4–4 forrpad | Lánc BE / KI: VSERVO, GND, VISSZA, DATA |
| J2 | 3 forrpad | A gyári szervó kábele: GND (sönt felé), VSERVO, jel |
| J3 | 1 forrpad | A gyári potméter csúszkája |
| J4 | 3 pad | Programozás (3V3, SWIO, GND) |

## Lábkiosztás (CH32V003F4U6)

| Port | QFN-20 láb | Funkció | Bekötés |
|---|---|---|---|
| PD6 | 20 | USART1_RX, belső felhúzó | DATA BE |
| PD5 | 19 | USART1_TX | DATA KI |
| PC3 | 10 | TIM1_CH3, 50–333 Hz, 1 µs felbontás | Szervójel (R20 át) |
| PA2 | 3 | OPP0 | Sönt (R17 + C10 szűrőn át) |
| PA1 | 2 | OPN0 | Erősítés-visszacsatolás (R15 / R16) |
| PD4 | 18 | OPO + ADC7 | Áramjel (műveleti erősítő kimenete) |
| PC4 | 11 | ADC2 | Potméter csúszka (osztón át) |
| PD2 | 16 | ADC3 | Szervótáp (osztón át) |
| PC5 | 12 | GPIO | LED piros |
| PD3 | 17 | TIM2_CH2 PWM | LED zöld (pulzálás) |
| PC6 | 13 | GPIO | LED kék |
| PD1 | 15 | SWIO | Programozás |
| PD7 | 1 | NRST | R8 felhúzó |
| PD0, PC0, PC1, PC2, PC7 | 5, 7, 8, 9, 14 | szabad | – |

## Táp

- A gyári szervó elektronikája **nem bírja a 2S akku 8,4 V-ját**: a DS3218 legfeljebb 6,8 V-ot, az MG996R 7,2 V-ot tűr.
- Ezért **láncanként egy 6,0–6,5 V-os UBEC** kell, kb. 10 A-es. A lánc VSERVO erén ez a feszültség fut.
- A modul a VSERVO-t méri: 5,6 V alatt sárga LED-del figyelmeztet, 4,8 V alatt vagy 7,4 V felett leállítja az impulzust.

## Kábelezés

- Modultól modulig 4 ér: **1 VSERVO, 2 GND, 3 VISSZA, 4 DATA**. A VISSZA a modulon csak átmegy.
- **Lezáró:** az utolsó modul KI csatlakozóján a 3. és 4. ér összekötve.
- Csatlakozó legalább 5 A-es legyen (pl. Molex Micro-Fit 3.0, 2 × 2).
- **Vezérlő oldal:** ESP32-S3 TX (GPIO17) → 100 Ω → az első modul DATA BE ere, RX (GPIO18) ← VISSZA ér.
- **A gyári szervó bekötése (J2):** a szervó barna (GND) ere a J2/1-re, azaz a sönt felé megy, **nem** közvetlenül a GND-re. A piros a VSERVO-ra, a narancs (jel) a J2/3-ra kerül.
- **Potméter (J3):** a szervó alsó fedelét kinyitva egy vékony vezetéket kell forrasztani a potméter középső lábára (csúszka), és kivezetni a J3-ra.

## Bekötési megjegyzések

- A 0,05 Ω-os söntön 2,5 A-nél 125 mV esik. Ennyivel „lebeg” a szervó GND-je a modulhoz képest, ami a 3,3 V-os jelszintnek nem gond.
- A legtöbb szervó elfogadja a 3,3 V-os vezérlőjelet. Ha egy típus mégsem, a PC3 után egy tranzisztoros szintillesztő kell.
- Ha a gyári panel a potmétert közvetlenül a szervótápról hajtja, a `POT_REF` regiszter 1-re állításával a mérés arányos lesz a tápfeszültséggel, így a táp ingadozása nem rontja a pozíciót.
- A digitális szervók (pl. DS3218) jel nélkül is tarthatják az utolsó pozíciót. A „nyomaték ki” ezeknél nem biztos, hogy elengedi a szervót.
