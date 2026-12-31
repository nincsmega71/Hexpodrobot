# Lánc-kiegészítő modul firmware – CH32V003F4U6

Firmware a gyári DS3218 / MG996R szervókhoz tett kiegészítő modulhoz: szervóimpulzus, pozíció- és árammérés, lánc-kommunikáció, RGB LED. Protokoll: [docs/lanc-protokoll.md](../../docs/lanc-protokoll.md).

## Fordítás és feltöltés

1. VS Code + PlatformIO bővítmény.
2. A `firmware/servo` mappa megnyitása (első alkalommal a PlatformIO letölti a CH32V platformot és a WCH NoneOS SDK-t).
3. Környezet kiválasztása: `ds3218` (comb, lábszár) vagy `mg996r` (csípő, héj). A különbség csak a 0x00 modellszám-regiszter.
4. WCH-LinkE programozó: SWIO, 3V3, GND a panel tesztpadjeire → **Upload**.

Méret: kb. 8,0 KB flash (16 KB-ból), 0,7 KB RAM (2 KB-ból). A beállítások az utolsó 1 KB-os flash-lapon vannak (0x08003C00).

## Fájlok

| Fájl | Tartalom |
|---|---|
| `src/config.h` | Lábkiosztás, PWM, ADC, védelmi határok – **élesztés előtt ellenőrizni** |
| `src/regs.c/h` | Regisztertábla, alapértékek, flash-mentés |
| `src/hw.c/h` | GPIO, TIM1 szervóimpulzus (1 µs, 50–333 Hz), belső műveleti erősítő, ADC + DMA, TIM2 (1 kHz ütem + zöld LED PWM), USART1 (RX PD6, TX PD5) |
| `src/control.c/h` | 1 kHz ciklus: mérés, pálya, impulzus a gyári szervónak, túláram / elakadás, védelmek |
| `src/chain.c/h` | Lánc-protokoll: bájtonkénti továbbítás, MOVE / REG / ENUM keretek, állapot hozzáfűzése |
| `src/led.c/h` | RGB állapot-LED színkód (zöld pulzálás, hibák, azonosítás) |
| `src/main.c` | Főciklus: busz, flash-mentés, LED |

## Élesztési sorrend

1. Kösd a modulra a gyári szervót (barna a J2-re, a sönt felé; piros a J4-re; narancs a J5-re) és a potméter csúszkáját (J3). Lezáró SH dugót tegyél a KI csatlakozóba.
2. `felsorol` → 1 modul, a LED zölden pulzál. `allapot`: a szervótáp kb. 6 V legyen.
3. `mozgat 0 0 500` – a szervó a gyári középállásba megy (1500 µs), a LED folyamatos zöld.
4. `kalibral 0` – a szervó −45°, +45° és 0° állásba megy, és a modul megtanulja a potméter nullpontját és skáláját. Utána az `allapot` pozíciója a parancsolt szöget mutatja.
5. Ha a pozíció a táp ingadozásával együtt mozog: `ir 0 0x16 1` (arányos potméter-mérés), majd újra `kalibral 0`.
6. 270°-os helyett 180°-os szervónál állítsd a meredekséget: `ir 0 0x12 1111 2` (1000 µs / 90°), majd `kalibral 0`.
7. Gyorsabb frissítés a DS3218-nál: `ir 0 0x14 200 2` (200 Hz).
8. Piros LED = leállító hiba (pl. elakadás): `torol 0`, utána újra `mozgat`.
