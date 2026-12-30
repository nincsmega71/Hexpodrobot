# Szervó firmware – CH32V003F4U6

Lánc-szervó firmware a DS3218 / MG996R szervókba épített saját panelhez. Protokoll: [docs/lanc-protokoll.md](../../docs/lanc-protokoll.md).

## Fordítás és feltöltés

1. VS Code + PlatformIO bővítmény.
2. A `firmware/servo` mappa megnyitása (első alkalommal a PlatformIO letölti a CH32V platformot és a WCH NoneOS SDK-t).
3. Környezet kiválasztása: `ds3218` (comb, lábszár) vagy `mg996r` (csípő, héj). A különbség csak a 0x00 modellszám-regiszter.
4. WCH-LinkE programozó: SWIO, 3V3, GND a panel tesztpadjeire → **Upload**.

Méret: kb. 8,3 KB flash (16 KB-ból), 0,7 KB RAM (2 KB-ból). A beállítások az utolsó 1 KB-os flash-lapon vannak (0x08003C00).

## Fájlok

| Fájl | Tartalom |
|---|---|
| `src/config.h` | Lábkiosztás, PWM, ADC, védelmi határok – **élesztés előtt ellenőrizni** |
| `src/regs.c/h` | Regisztertábla, alapértékek, flash-mentés |
| `src/hw.c/h` | GPIO, TIM1 PWM (20 kHz), ADC + DMA, TIM2 (1 kHz ütem + zöld LED PWM), USART1 (RX PD6, TX PD5) |
| `src/control.c/h` | 1 kHz szabályzás: mérés, pálya, PID, áramkorlát, védelmek |
| `src/chain.c/h` | Lánc-protokoll: bájtonkénti továbbítás, MOVE / REG / ENUM keretek, állapot hozzáfűzése |
| `src/led.c/h` | RGB állapot-LED színkód (zöld pulzálás, hibák, azonosítás) |
| `src/main.c` | Főciklus: busz, flash-mentés, LED |

## Élesztési sorrend

1. Lezárót tegyél az egyetlen modul KI csatlakozójára (3–4 ér), és kösd be a vezérlőt. Bekapcsolás után a LED kéken villog.
2. `felsorol` → 1 modul. A LED zölden pulzál (kapja a kereteket, nyomaték kikapcsolva).
3. Motor nélkül: `allapot` – a feszültség, a potméter és az áram értékei legyenek értelmesek.
4. `nulla 0` – a mostani állás legyen 0 fok (a LED 1 s-ig lila).
5. Kis `Kp`-vel (`ir 0 0x10 512 2`) és alacsony max. kitöltéssel (`ir 0 0x16 300 2`) kapcsold be a nyomatékot: `nyomatek 0 1` (a LED folyamatos zöld).
6. Ha a szervó rossz irányba indul és nekimegy a végállásnak, kapcsold ki. Fordítsd meg a motor két vezetékét, **vagy** írd be: `irany 0 1`. Ez a potméter- és a motorirányt együtt fordítja; ha csak az egyik fordított, a motorvezetékeket kell cserélni.
7. Növeld a `Kp`-t és a `Kd`-t, amíg a mozgás gyors, de nem leng.
8. Piros LED = nyomatékot leállító hiba (pl. túlterhelés): `torol 0`, utána újra `nyomatek 0 1`.
