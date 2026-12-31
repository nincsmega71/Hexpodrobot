# Szervópanel – KiCad

Kapcsolási rajz: `servo-board.kicad_sch` (KiCad 7 formátum, KiCad 8/9 megnyitja és frissíti), PDF: [servo-board.pdf](servo-board.pdf).
A saját szimbólumok a projekt mellé tett `Hexpod.kicad_sym` könyvtárban vannak (`sym-lib-table` be van állítva).

![Kapcsolási rajz](../../docs/img/szervopanel-kapcsolas.svg)

A hálózatok címkékkel kapcsolódnak: az azonos nevű címkék össze vannak kötve. A rajz netlistáját géppel ellenőriztem, mind a 90 lábkötés a terv szerinti.

**3.4 változat (2026-12-31): LED XL-1615RGBC-RF, lábak az adatlap szerint 1 R, 2 A, 3 G, 4 B; a footprint 270°-kal elforgatva, a réz változatlan (kék PC5, piros PC6).**

**3.3 változat (2026-12-31): LED-lábkiosztás az XL-1615RGBC-YG adatlapja szerint (2 = kék, 4 = piros), pad 0,45 × 0,65 mm; piros PC6, kék PC5.**

**3.2 változat (2026-12-31): TPS70933 (SOT-23-5) LDO, XL-1615RGBC LED saját footprinttel, 2 mm-es táppadok, kész 4 rétegű NYÁK.**

**3.1 változat (2026-12-31): JST SH 3P a lánc jeleihez, külön táppadok, 22 µF kerámia, alsó programozó padok.**

**3. változat (2026-12-31): lánc-kiegészítő modul gyári szervóhoz.** A gyári szervó elektronikája marad. A modul szervóimpulzust ad, a potméter csúszkájáról és egy söntről visszaméri a pozíciót és az áramot, és láncban kommunikál. Motorvezérlő IC nincs rajta. Leírás: [docs/szervopanel.md](../../docs/szervopanel.md), protokoll: [docs/lanc-protokoll.md](../../docs/lanc-protokoll.md).

## Fő alkatrészek

| Jel | Alkatrész | Tok | Megjegyzés |
|---|---|---|---|
| U1 | CH32V003F4U6 | QFN-20 3 × 3 mm, 0,4 mm | EP (21) = VSS; a belső műveleti erősítő méri az áramot |
| U3 | TPS70933DBV | SOT-23-5 (1 IN, 2 GND, 3 EN, 4 NC, 5 OUT) | Vin max. 30 V, 150 mA; EN szabadon = bekapcsolva (EN max. 6,5 V) |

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
| 12 | PC5 | GPIO | LED_B |
| 13 | PC6 | GPIO | LED_R |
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
| C1 | 22 µF / 10 V X5R | 1206 | VSERVO puffer |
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
| R9 / R13 / R14 | 33 Ω / 47 Ω / 220 Ω | 0402 | RGB LED kék / zöld / piros |
| R15 / R16 | 100 kΩ 1% / 10 kΩ 1% | 0402 | Műveleti erősítő, erősítés 11 |
| R17 | 1 kΩ | 0402 | Áramjel szűrő |
| R18 | 0,05 Ω 1%, ≥0,5 W | 1206 | Sönt a szervó GND-jében |
| R20 | 220 Ω | 0402 | Szervójel soros ellenállás |
| D1, D3 | PESD3V3S1BB (vagy hasonló) | SOD-323 | ESD-védelem, DATA BE és DATA KI |
| D2 | **XL-1615RGBC-RF** (LCSC C965840), RGB közös anód | 1,6 × 1,5 mm, saját footprint: `Hexpod:LED_RGB_1615_1.6x1.5mm` | Lábak az adatlap szerint: 1 R, 2 A, 3 G, 4 B; pad 0,45 × 0,65 mm. A NYÁK-on 270°-kal elforgatva ül. |
| J1 | LÁNC BE: GND, VISSZA, DATA BE | JST SH 3P vízszintes SMD (`Connector_JST:JST_SH_SM03B-SRSS-TB_1x03-1MP_P1.00mm_Horizontal`) | Jel az előző modultól |
| J6 | LÁNC KI: GND, VISSZA, DATA KI | JST SH 3P, mint J1 | Jel a következő modulhoz; az utolsónál lezáró dugó (2–3 összekötve) |
| J7 / J8 | V+ BE / GND BE | 2,0 × 2,0 mm pad (`TestPoint_Pad_2.0x2.0mm`) | Vastag tápvezeték az előző modultól |
| J9 / J10 | V+ KI / GND KI | 2,0 × 2,0 mm pad | Vastag tápvezeték a következő modulhoz |
| J2 | SZERVÓ GND (barna, sönt felé) | 1,5 × 1,5 mm pad | A gyári szervó kábele |
| J4 | SZERVÓ V+ (piros) | 1,5 × 1,5 mm pad | |
| J5 | SZERVÓ JEL (narancs) | 1,5 × 1,5 mm pad | |
| J3 | POT CSÚSZKA | 1,5 × 1,5 mm pad | Vezeték a gyári potméter középső lábáról |
| TP1–TP3 | PROG: 3V3, SWIO, GND | Ø1 mm pad (`TestPoint_Pad_D1.0mm`) | Alsó oldal, rugós tűs programozáshoz |

## NYÁK (servo-board.kicad_pcb)

**26 × 11 mm, 4 réteg, kétoldalas beültetés.** Automatikusan huzalozva (Freerouting), DRC hibamentes a lenti szabályokkal.

| | |
|---|---|
| Rétegek | F.Cu, In1.Cu, In2.Cu, B.Cu; mind a négyen GND-kiöntés |
| Sáv / szigetelés | 0,15 / 0,127 mm (táp: 0,4 mm) |
| Via | 0,45 mm / 0,2 mm furat |
| Széltávolság | 0,2 mm |
| Felső oldal | J1, J6 (SH a két végen), U1, U3, D2, R9, R13, R14, szervópadok (J2, J4, J5), J3 |
| Alsó oldal | J7–J10 táppadok a sarkokban, R18 sönt, C1–C5, D1, D3, 0402 passzívok, TP1–TP3 |

![Felső oldal](../../docs/img/nyak-felso.png)
![Alsó oldal (tükrözve)](../../docs/img/nyak-also.png)

Gyártáshoz: [gyartas/servo-board-gerber.zip](gyartas) (Gerber + fúrás) és `servo-board-pos.csv` (beültetési pozíciók). A JLCPCB-hez a BOM-ot és a CPL-t KiCadben a **Fabrication Toolkit** bővítménnyel is elkészítheted.

Miért 4 réteg: két rétegen a QFN körüli átvezetések nem fértek el ekkora panelen. A JLCPCB-nél a kis méretű 4 rétegű panel ára alig tér el a kétrétegűtől.

## A NYÁK-tervhez

- A sönt (R18) és a szervó GND-útja (J2 → R18 → GND) legyen rövid és széles. A műveleti erősítő bemenetét (R17) Kelvin-bekötéssel, közvetlenül a sönt padjáról vezesd.
- C4 és C5 az U1 VDD lába mellé kerüljön.
- A szervó áramát nem kell a modul GND-plánján végigvezetni: a J2 → R18 → GND csillagpont legyen a J8/J10 GND-táppadok mellett.
