# Szervópanel – KiCad

Kapcsolási rajz: `servo-board.kicad_sch` (KiCad 7 formátum, KiCad 8/9 megnyitja és frissíti), PDF: [servo-board.pdf](servo-board.pdf).
A saját szimbólumok a projekt mellé tett `Hexpod.kicad_sym` könyvtárban vannak (`sym-lib-table` be van állítva).

![Kapcsolási rajz](../../docs/img/szervopanel-kapcsolas.svg)

A hálózatok címkékkel kapcsolódnak: az azonos nevű címkék össze vannak kötve. A rajz netlistáját géppel ellenőriztem, mind a 88 lábkötés a terv szerinti.

**3. változat (2026-12-31): lánc-kiegészítő modul gyári szervóhoz.** A gyári szervó elektronikája marad. A modul szervóimpulzust ad, a potméter csúszkájáról és egy söntről visszaméri a pozíciót és az áramot, és láncban kommunikál. Motorvezérlő IC nincs rajta. Leírás: [docs/szervopanel.md](../../docs/szervopanel.md), protokoll: [docs/lanc-protokoll.md](../../docs/lanc-protokoll.md).

## Fő alkatrészek

| Jel | Alkatrész | Tok | Megjegyzés |
|---|---|---|---|
| U1 | CH32V003F4U6 | QFN-20 3 × 3 mm, 0,4 mm | EP (21) = VSS; a belső műveleti erősítő méri az áramot |
| U3 | HT7533-1 | SOT-89 (1 GND, 2 VIN, 3 VOUT) | Vin max. 30 V, 100 mA |

## CH32V003F4U6 lábkiosztás (QFN-20)

| Láb | Port | Funkció | Hálózat |
|---|---|---|---|
| 1 | PD7 | NRST | NRST (R8 10k felhúzó) |
| 2 | PA1 | OPN0 | CUR_FB (R15 / R16) |
| 3 | PA2 | OPP0 | CUR_IN (sönt, R17 + C10) |
| 4 | VSS | | GND |
| 5 | PD0 | – | nem bekötött |
| 6 | VDD | | +3V3 |
| 7 | PC0 | – | nem bekötött |
| 8 | PC1 | – | nem bekötött |
| 9 | PC2 | – | nem bekötött |
| 10 | PC3 | TIM1_CH3 | SERVO_PWM → R20 → szervójel |
| 11 | PC4 | ADC2 | POT_ADC (R4 / R19 osztó) |
| 12 | PC5 | GPIO | LED_R |
| 13 | PC6 | GPIO | LED_B |
| 14 | PC7 | – | nem bekötött |
| 15 | PD1 | SWIO | SWIO (programozás) |
| 16 | PD2 | ADC3 | VS_SENSE (R2 / R3 osztó) |
| 17 | PD3 | TIM2_CH2 | LED_G (PWM) |
| 18 | PD4 | OPO / ADC7 | CUR_OUT (áramjel) |
| 19 | PD5 | USART1_TX | TXD → R12 → DATA KI |
| 20 | PD6 | USART1_RX | RXD ← R5 ← DATA BE |
| 21 | EP | | GND |

A lábkiosztás a CH32V003F4U6 QFN-20 kiosztási ábrájával egyeztetve: a műveleti erősítő lábai OPP0 = PA2, OPN0 = PA1, kimenet PD4.

## Alkatrészlista

| Jel | Érték | Tok | Funkció |
|---|---|---|---|
| C1 | 100 µF / 16 V polimer | 5 × 5,4 mm | VSERVO puffer |
| C2 | 100 nF / 25 V | 0402 | VSERVO szűrés |
| C3 | 1 µF / 25 V | 0603 | LDO bemenet |
| C4 | 10 µF / 10 V | 0603 | LDO kimenet |
| C5 | 100 nF | 0402 | U1 VDD |
| C8 | 100 nF | 0402 | Potméter-osztó szűrő |
| C9 | 100 nF | 0402 | Szervótáp-mérés szűrő |
| C10 | 100 nF | 0402 | Áramjel szűrő |
| R2 / R3 | 100 kΩ / 47 kΩ | 0402 | Szervótáp-osztó |
| R4 / R19 | 100 kΩ / 100 kΩ | 0402 | Potméter-csúszka osztó |
| R5 / R12 | 100 Ω | 0402 | DATA BE / KI soros ellenállás |
| R8 | 10 kΩ | 0402 | NRST felhúzó |
| R9 / R13 / R14 | 220 Ω / 47 Ω / 33 Ω | 0402 | RGB LED piros / zöld / kék |
| R15 / R16 | 100 kΩ 1% / 10 kΩ 1% | 0402 | Műveleti erősítő, erősítés 11 |
| R17 | 1 kΩ | 0402 | Áramjel szűrő |
| R18 | 0,05 Ω 1%, ≥0,5 W | 1206 | Sönt a szervó GND-jében |
| R20 | 220 Ω | 0402 | Szervójel soros ellenállás |
| D1, D3 | PESD3V3S1BB (vagy hasonló) | SOD-323 | ESD-védelem, DATA BE és DATA KI |
| D2 | RGB LED, közös anód (pl. XL-1615RGBC) | kb. 1,6 × 1,5 mm | A footprint (`LED_SMD:LED_RGB_1210`) helyőrző: a választott LED-hez cserélni, a lábsorrendet (A, R, G, B) egyeztetni |
| J1 | BE: VSERVO, GND, VISSZA, DATA BE | 2,54 mm-es 4 pólusú tüskesor-footprint (forrpad) | Kábel az előző modultól |
| J6 | KI: VSERVO, GND, VISSZA, DATA KI | 2,54 mm-es 4 pólusú tüskesor-footprint (forrpad) | Kábel a következő modulhoz; az utolsónál lezáró (3–4 összekötve) |
| J2 | SZERVÓ: GND (sönt felé), VSERVO, jel | 2,54 mm-es 3 pólusú tüskesor-footprint (forrpad) | A gyári szervó kábele |
| J3 | POT CSÚSZKA | 1 forrpad | Vezeték a gyári potméter középső lábáról |
| J4 | PROG: 3V3, SWIO, GND | 2,54 mm-es 3 pólusú tüskesor-footprint | Rugós tűs befogóhoz vagy tüskesorhoz |

## A NYÁK-tervhez

- A sönt (R18) és a szervó GND-útja (J2/1 → R18 → GND) legyen rövid és széles. A műveleti erősítő bemenetét (R17) Kelvin-bekötéssel, közvetlenül a sönt padjáról vezesd.
- C4 és C5 az U1 VDD lába mellé kerüljön.
- A szervó áramát nem kell a modul GND-plánján végigvezetni: a J2/1 → R18 → GND csillagpont legyen a J1/J6 GND-padjai mellett.
- Méretcél: kb. 12 × 25 mm, egyoldalas beültetés.
