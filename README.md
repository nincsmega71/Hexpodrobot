# Hexpodrobot

Hatlábú, gömbbé összecsukható robot (Kåre Halvorsen MorpHex robotja alapján), saját fejlesztésű lánc-szervókkal.

![Lánc-topológia](docs/img/lanc-topologia.svg)

## A koncepció röviden

- **24 szervó**: 6 láb × 3 ízület (csípő, comb, lábszár) + 6 felső héjszelet.
- **Saját lánc-szervók**: a DS3218 és MG996R szervók gyári elektronikája helyére egy CH32V003F4U6 + DRV8876 panel kerül. A modulok WS2812-szerű láncba vannak fűzve (1 Mbit/s UART). Mindegyik leveszi a saját parancsát, hozzáfűzi az állapotát, a kör az utolsó modul lezárójával és a kábel átmenő VISSZA erével zárul. Egyforma modulok, egyforma firmware, címbeállítás nélkül.
- **RGB állapot-LED** minden modulon: zöld pulzál / zöld / sárga / piros / kék / fehér azonosítás – ránézésre látszik, hol van hiba a láncban.
- **Központi vezérlő**: ESP32-S3. Láncanként egy UART (TX ki, RX a VISSZA érről), így marad kapacitás kamerára és egyéb feladatokra.
- **Gömb**: Ø ~32 cm, 12 egyforma héjszelet (6 alsó a lábszárakon, 6 felső a nyitószervókon).
- **Táp**: 2S LiPo (4000–5000 mAh, ≥30C), a motorok közvetlenül az akkuról, PWM-mel korlátozott feszültséggel.
- **IMU**: ICM-42688-P (6 tengely, SPI).

## Mappák

| Mappa | Tartalom |
|---|---|
| [docs/lanc-protokoll.md](docs/lanc-protokoll.md) | Lánc-protokoll: kábelezés, keretek (MOVE, REG, ENUM), regisztertábla, LED-színkód |
| [docs/szervopanel.md](docs/szervopanel.md) | Szervópanel: alkatrészlista, lábkiosztás, bekötés |
| [docs/mechanika.md](docs/mechanika.md) | Szervóválasztás, lábméretek, gömb, héjnyitó mechanizmus |
| [firmware/servo](firmware/servo) | CH32V003F4U6 firmware (VS Code + PlatformIO) |
| [firmware/master/HexMaster](firmware/master/HexMaster) | ESP32-S3 program (Arduino IDE): lánc-teszt, beállítás, lábkinematika |
| [hardware/servo-board](hardware/servo-board) | KiCad kapcsolási rajz, PDF, saját szimbólumok |
| [mechanics](mechanics) | SolidWorks-makrók (.swb): héjszelet, szervótest, lábszakasz, héjnyitó konzol |

## Állapot

| Rész | Állapot |
|---|---|
| Koncepció, lánc-protokoll, panelterv | kész (2. változat: lánc + RGB LED) |
| Szervó firmware | lánc-protokollal lefordul (8,3 KB flash, 0,7 KB RAM); a protokoll PC-s szimulációban 3 modulon ellenőrizve, hardveren még nem tesztelt |
| Mester program | lánc-változat, hardveren még nem tesztelt |
| KiCad kapcsolási rajz | 2. változat kész, netlista ellenőrizve ([hardware/servo-board](hardware/servo-board)) |
| KiCad NYÁK | következő lépés |
| Mechanika (SolidWorks) | első makrók kész, SolidWorksben még nem futtatva |

## Első lépések

1. **Szervó szétszedése:** egy MG996R és egy DS3218 esetén mérd meg a potméter ellenállását, a teljes elfordulást, és a motor tekercsellenállását.
2. **Próbapanel:** CH32V003 fejlesztőpanel + DRV8876 modul + egy szervó motorja és potmétere.
3. **Szervó firmware:** VS Code + PlatformIO, `firmware/servo` mappa megnyitása, `ds3218` vagy `mg996r` környezet, feltöltés WCH-LinkE programozóval (SWIO láb).
4. **Mester:** Arduino IDE, `firmware/master/HexMaster/HexMaster.ino`, alaplap: ESP32S3 Dev Module. A soros monitoron (115200, „Új sor”) a `sugo` parancs listázza a lehetőségeket.
5. **Lánc bekötése:** ESP32 TX (GPIO17) → 100 Ω → az első modul DATA BE ere, RX (GPIO18) ← VISSZA ér, közös GND. Az utolsó modul KI csatlakozójára lezáró (3–4 ér összekötve). A modulok LED-je kéken villog, amíg nem kapnak keretet.
6. **Élesztés a soros monitorról:** `felsorol` → (a LED-ek zölden pulzálnak) → `azonosit 0` → `nulla 0` → `nyomatek 0 1` → `mozgat 0 30 500` → `allapot`.
7. **PID-hangolás:** `ir 0 0x10 <Kp> 2`, `ir 0 0x14 <Kd> 2` (a nyomatékot a program ilyenkor kikapcsolja), majd újra `mozgat`.
8. **Sorrend:** a szervókra a láncbeli helyükkel hivatkozunk (0 = első). Lábanként csípő, comb, lábszár sorrendben fűzd őket, így a `lab` parancs közvetlenül használható.

## Ellenőrizendő élesztés előtt

- A DRV8876RGT VQFN-16 footprint hűtőpad-méretét a TI RGT tokrajzával egyeztetni.
- A beállítások flash-címe (`SETTINGS_FLASH_ADDR`) és a CH32V003 törlési egysége.
- Az RGB LED footprintje és lábsorrendje (A, R, G, B) a választott típushoz, valamint a három LED-ellenállás értéke a nyitófeszültségekhez.
