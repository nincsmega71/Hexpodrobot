# Lánc-kiegészítő modul (gyári szervóhoz)

A gyári szervó elektronikája változatlan marad, mert abban már benne van a teljes szabályzás (motorvezérlő, H-híd, potméteres visszacsatolás). A modul csak kiegészíti:

- **parancs:** szervóimpulzust ad a gyári jelbemenetre,
- **visszajelzés:** a gyári potméter csúszkájáról méri a valódi pozíciót, és egy söntön a szervó áramát,
- **lánc:** a [lánc-protokoll](lanc-protokoll.md) szerint kommunikál, egyforma modulokkal és firmware-rel,
- **állapot:** RGB LED-del jelez.

Fő alkatrészek: **CH32V003F4U6** (QFN-20, beépített műveleti erősítővel), **TPS70933** LDO (SOT-23-5), sönt, RGB LED. Motorvezérlő IC nem kell. A panel kicsi, a szervóra vagy mellé is felszerelhető. A szervó belsejéből csak egy vezeték jön ki, a potméter csúszkájáról. A teljes kapcsolási rajz: [hardware/servo-board](../hardware/servo-board).

![Kiegészítő modul blokkvázlata](img/szervopanel-blokk.svg)

## Alkatrészek

| Pozíció | Alkatrész | Feladat |
|---|---|---|
| U1 | CH32V003F4U6 (QFN-20) | Lánc, szervóimpulzus, ADC, belső műveleti erősítő az árammérőhöz |
| U3 | TPS70933DBV (SOT-23-5) | 3,3 V a szervótápról, Vin max. 30 V |
| R18 | 0,05 Ω 1%, 1206 | Sönt a szervó GND-vezetékében |
| R15, R16 | 100 kΩ / 10 kΩ 1% | Erősítés 11 → 0,55 V/A (kb. 6 A-ig mér) |
| R17 + C10 | 1 kΩ + 100 nF | Az áramjel RC szűrője |
| R4, R19 + C8 | 100 kΩ / 100 kΩ + 100 nF | Potméter-csúszka osztó (max. ~6,6 V) és szűrő |
| R2, R3 + C9 | 100 kΩ / 47 kΩ + 100 nF | Szervótáp-mérés (6,5 V → 2,08 V) |
| R20 | 220 Ω | Soros ellenállás a szervójel kimeneten |
| D2 + R9, R13, R14 | XL-1615RGBC-RF (1,6 × 1,5 mm), közös anód + 33 / 47 / 220 Ω (kék / zöld / piros) | Állapotjelzés |
| R5, R12 + D1, D3 | 100 Ω + PESD3V3S1BB | DATA BE / KI soros ellenállás és ESD-védelem |
| C1 | 22 µF / 10 V X5R, 1206 | VSERVO puffer |
| C2–C5 | lásd [alkatrészlista](../hardware/servo-board) | Táp szűrése |
| J1 / J6 | JST SH 3P, vízszintes SMD | Lánc jel BE / KI: GND, VISSZA, DATA |
| J7–J10 | 2,0 × 2,0 mm forrpad (alsó oldal) | Lánc táp: V+ BE, GND BE, V+ KI, GND KI |
| J2 / J4 / J5 | 1,5 × 1,5 mm forrpad | A gyári szervó kábele: GND (sönt felé), V+, jel |
| J3 | 1,5 × 1,5 mm forrpad | A gyári potméter csúszkája |
| TP1–TP3 | Ø1 mm pad (alsó oldal) | Programozás rugós tűvel: 3V3, SWIO, GND |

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
| PC5 | 12 | GPIO | LED kék |
| PD3 | 17 | TIM2_CH2 PWM | LED zöld (pulzálás) |
| PC6 | 13 | GPIO | LED piros |
| PD1 | 15 | SWIO | Programozás |
| PD7 | 1 | NRST | R8 felhúzó |
| PD0, PC0, PC1, PC2, PC7 | 5, 7, 8, 9, 14 | szabad | – |

## Táp

- A gyári szervó elektronikája **nem bírja a 2S akku 8,4 V-ját**: a DS3218 legfeljebb 6,8 V-ot, az MG996R 7,2 V-ot tűr.
- Ezért **láncanként egy 6,0–6,5 V-os UBEC** kell, kb. 10 A-es. A lánc VSERVO erén ez a feszültség fut.
- A modul a VSERVO-t méri: 5,6 V alatt sárga LED-del figyelmeztet, 4,8 V alatt vagy 7,4 V felett leállítja az impulzust.

## Kábelezés

- **Jel:** modultól modulig 3 eres SH kábel: **1 GND, 2 VISSZA, 3 DATA**. A VISSZA a modulon csak átmegy.
- **Táp:** két vastag (18–20 AWG) vezeték, V+ és GND, a J7/J8 padokról a J9/J10 padokra, onnan a következő modulra.
- **Lezáró:** az utolsó modul KI csatlakozójába SH dugó, a 2. és 3. ér összekötve.
- **Vezérlő oldal:** ESP32-S3 TX (GPIO17) → 100 Ω → az első modul DATA ere, RX (GPIO18) ← VISSZA ér, GND közös.
- **A gyári szervó bekötése:** a szervó barna (GND) ere a **J2**-re kerül, azaz a sönt felé megy, **nem** közvetlenül a GND-re. A piros ér a **J4**-re (V+), a narancs (jel) a **J5**-re.
- **Potméter (J3):** a szervó alsó fedelét kinyitva egy vékony vezetéket kell forrasztani a potméter középső lábára (csúszka), és kivezetni a J3-ra.

## NYÁK

**26 × 11 mm, 4 réteg, kétoldalas beültetés.** Részletek és gyártófájlok: [hardware/servo-board](../hardware/servo-board).

![Felső oldal](img/nyak-felso.png)
![Alsó oldal (tükrözve)](img/nyak-also.png)

- Felül: a két SH csatlakozó a végeken, a QFN, az LDO, a LED és ellenállásai, alul a szervópadok (J2 GND, J4 V+, J5 jel) és a potméterpad (J3).
- Alul: a V+ / GND táppadok a sarkokban, a sönt, a kondenzátorok, az ESD-diódák, a 0402 passzívok és a három programozó pad.
- Mivel az alsó oldalon is vannak alkatrészek, a modul 1–2 mm-es habszalaggal vagy 3D-nyomtatott tartóval rögzíthető a szervóra.

## Bekötési megjegyzések

- A 0,05 Ω-os söntön 2,5 A-nél 125 mV esik. Ennyivel „lebeg” a szervó GND-je a modulhoz képest, ami a 3,3 V-os jelszintnek nem gond.
- A legtöbb szervó elfogadja a 3,3 V-os vezérlőjelet. Ha egy típus mégsem, a PC3 után egy tranzisztoros szintillesztő kell.
- Ha a gyári panel a potmétert közvetlenül a szervótápról hajtja, a `POT_REF` regiszter 1-re állításával a mérés arányos lesz a tápfeszültséggel, így a táp ingadozása nem rontja a pozíciót.
- A digitális szervók (pl. DS3218) jel nélkül is tarthatják az utolsó pozíciót. A „nyomaték ki” ezeknél nem biztos, hogy elengedi a szervót.
