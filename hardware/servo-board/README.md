# Szervópanel – KiCad

Kapcsolási rajz: `servo-board.kicad_sch` (KiCad 7 formátum, KiCad 8/9 megnyitja és frissíti), PDF: [servo-board.pdf](servo-board.pdf).
A saját szimbólumok a projekt mellé tett `Hexpod.kicad_sym` könyvtárban vannak (`sym-lib-table` be van állítva).

![Kapcsolási rajz](../../docs/img/szervopanel-kapcsolas.svg)

A hálózatok címkékkel kapcsolódnak: az azonos nevű címkék össze vannak kötve. A rajz netlistáját géppel ellenőriztem, mind a 110 lábkötés a terv szerinti.

A 2. változat (2026-12-30) a lánc-protokollhoz készült: külön DATA BE (PD6) és DATA KI (PD5), átmenő VISSZA ér, RGB állapot-LED. Leírás: [docs/lanc-protokoll.md](../../docs/lanc-protokoll.md).

## Fő IC-k

| Jel | Alkatrész | Tok | Megjegyzés |
|---|---|---|---|
| U1 | CH32V003F4U6 | QFN-20 3 × 3 mm, 0,4 mm | EP (21) = VSS |
| U2 | DRV8876RGT | VQFN-16 3 × 3 mm, 0,5 mm + hűtőpad (17) | PMODE = GND (PH/EN), IMODE = GND |
| U3 | HT7533-1 | SOT-89 (1 GND, 2 VIN, 3 VOUT) | Vin max. 30 V, 100 mA |

## CH32V003F4U6 lábkiosztás (QFN-20)

| Láb | Port | Funkció | Hálózat |
|---|---|---|---|
| 1 | PD7 | NRST | NRST (R8 10k felhúzó) |
| 2 | PA1 | ADC A1 | IPROPI |
| 3 | PA2 | ADC A0 | POT_ADC |
| 4 | VSS | | GND |
| 5 | PD0 | – | nem bekötött |
| 6 | VDD | | +3V3 |
| 7 | PC0 | GPIO | nSLEEP |
| 8 | PC1 | GPIO | nFAULT |
| 9 | PC2 | GPIO | PH_DIR |
| 10 | PC3 | TIM1_CH3 | PWM_EN |
| 11 | PC4 | ADC A2 | VBAT_SENSE |
| 12 | PC5 | GPIO | LED_R (RGB piros) |
| 13 | PC6 | GPIO | LED_B (RGB kék) |
| 14 | PC7 | – | nem bekötött |
| 15 | PD1 | SWIO | SWIO (programozás) |
| 16 | PD2 | ADC A3 | NTC |
| 17 | PD3 | – | nem bekötött |
| 18 | PD4 | TIM2_CH1 | LED_G (RGB zöld, PWM) |
| 19 | PD5 | USART1_TX | TXD → R12 → DATA KI |
| 20 | PD6 | USART1_RX | RXD ← R5 ← DATA BE |
| 21 | EP | | GND |

A lábkiosztás a CH32V003F4U6 QFN-20 kiosztási ábrájával egyeztetve (2026-11-14): minden láb egyezik.

## Alkatrészlista

| Jel | Érték | Tok | Funkció |
|---|---|---|---|
| C1 | 100 µF / 16 V polimer | 5 × 5,4 mm | VBAT puffer a DRV8876 VM-nél |
| C2 | 100 nF / 25 V | 0402 | VM szűrés |
| C3 | 1 µF / 25 V | 0603 | LDO bemenet |
| C4 | 10 µF / 10 V | 0603 | LDO kimenet |
| C5 | 100 nF | 0402 | U1 VDD |
| C6 | 100 nF / 16 V | 0402 | DRV8876 VCP–VM |
| C7 | 22 nF / 25 V (VM-tűrésű) | 0402 | DRV8876 CPH–CPL |
| C8 | 100 nF | 0402 | Potméter RC szűrő |
| C9 | 100 nF | 0402 | Akkufeszültség-mérés szűrő |
| R1 | 1 kΩ 1% | 0402 | IPROPI → 1 V/A |
| R2 / R3 | 100 kΩ / 33 kΩ | 0402 | Akkufeszültség-osztó |
| R4 | 1 kΩ | 0402 | Potméter RC szűrő |
| R5 | 100 Ω | 0402 | DATA BE soros ellenállás |
| R12 | 100 Ω | 0402 | DATA KI soros ellenállás |
| R6 / R7 | 10 kΩ 1% / 33 kΩ 1% | 0402 | VREF ≈ 2,53 V → áramkorlát ≈ 2,5 A |
| R8 | 10 kΩ | 0402 | NRST felhúzó |
| R9 | 220 Ω | 0402 | RGB LED piros |
| R13 | 47 Ω | 0402 | RGB LED zöld (InGaN, ~2,9 V) |
| R14 | 33 Ω | 0402 | RGB LED kék (InGaN, ~3 V) |
| R10 | 10 kΩ | 0402 | NTC felhúzó |
| R11 | 10 kΩ | 0402 | nFAULT felhúzó |
| D1, D3 | PESD3V3S1BB (vagy hasonló 3,3 V TVS) | SOD-323 | ESD-védelem, DATA BE és DATA KI |
| D2 | RGB LED, közös anód (pl. XL-1615RGBC) | kb. 1,6 × 1,5 mm | Állapot színkóddal. A footprint (`LED_SMD:LED_RGB_1210`) helyőrző: a választott LED-hez cserélni, a lábsorrendet (A, R, G, B) egyeztetni |
| J1 | BE: VBAT, GND, VISSZA, DATA BE | 4 forrpad | Kábel az előző modultól |
| J6 | KI: VBAT, GND, VISSZA, DATA KI | 4 forrpad | Kábel a következő modulhoz; az utolsónál lezáró (3–4 összekötve) |
| J2 | Motor A, B | 2 forrpad | |
| J3 | Potméter: 3V3, csúszka, GND | 3 forrpad | |
| J4 | Programozás: 3V3, SWIO, GND | 3 pad | Rugós tűs befogóhoz |
| J5 | NTC (opcionális) | 2 pad | Nem kell beültetni |

## A NYÁK-tervhez

- A footprintek a KiCad alapkönyvtár neveire hivatkoznak. A DRV8876RGT-hez `Package_DFN_QFN:VQFN-16-1EP_3x3mm_P0.5mm_EP1.68x1.68mm` van megadva. Ez egyezik a TI RGT0016C tokrajzával (hűtőpad 1,68 ± 0,07 mm négyzet, 0,5 mm osztás, lábpadok 0,6 × 0,24 mm, külső méret 2,8 mm).

## DRV8876RGT lábkiosztás (VQFN-16)

| Láb | Név | Hálózat |
|---|---|---|
| 1 | nSLEEP | nSLEEP |
| 2 | nFAULT | nFAULT |
| 3 | VREF | VREF |
| 4 | IPROPI | IPROPI |
| 5 | IMODE | GND |
| 6 | OUT1 | MOT_A |
| 7 | PGND | GND |
| 8 | OUT2 | MOT_B |
| 9 | VM | VBAT |
| 10 | VCP | VCP |
| 11 | CPH | CPH |
| 12 | CPL | CPL |
| 13 | GND | GND |
| 14 | PMODE | GND |
| 15 | EN/IN1 | PWM_EN |
| 16 | PH/IN2 | PH_DIR |
| 17 | hűtőpad | GND |
- A motoráram hurka (C1 → VM → OUT1/OUT2 → motor → PGND) legyen rövid és széles, ne fusson az ADC-jelek (PA1, PA2, PC4) alatt.
- U2 hűtőpadja (17): a TI ajánlása szerint 4 db Ø0,2 mm-es via ±0,58 mm-re a középponttól (+ opcionálisan egy középen), az alsó GND-plánhoz. A pad alatti viák legyenek tömítettek vagy lefedettek (plugged/tented), különben a forraszpaszta lefolyik. Stencil a hűtőpadra: 1,55 mm négyzet (85%), 0,125 mm vastag stencillel.
- C4 és C5 az U1 VDD lába mellé, C6 és C7 közvetlenül a DRV8876 lábaihoz.
- Méretcél: kb. 18 × 30 mm, kétoldalas, hogy a DS3218 és az MG996R házába is beférjen.
