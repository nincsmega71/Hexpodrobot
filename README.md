# Hexpodrobot

Hatlábú, gömbbé összecsukható robot (Kåre Halvorsen MorpHex robotja alapján), gyári szervókkal és saját lánc-kiegészítő modulokkal.

![Lánc-topológia](docs/img/lanc-topologia.svg)

## A koncepció röviden

- **24 szervó**: 6 láb × 3 ízület (csípő, comb, lábszár) + 6 felső héjszelet.
- **Gyári szervók + kiegészítő modul**: a DS3218 és MG996R elektronikája változatlan marad. Mindegyikre egy kis CH32V003F4U6-os modul kerül, ami szervóimpulzust ad, a potméter csúszkájáról és egy söntről visszaméri a pozíciót és az áramot.
- **Lánc**: a modulok WS2812-szerű láncba vannak fűzve (1 Mbit/s UART). Mindegyik leveszi a saját parancsát és hozzáfűzi az állapotát. A kör az utolsó modul lezárójával és a kábel átmenő VISSZA erével zárul. Egyforma modulok, egyforma firmware, címbeállítás nélkül.
- **RGB állapot-LED** minden modulon: zöld pulzál / zöld / sárga / piros / kék / fehér azonosítás – ránézésre látszik, hol van hiba a láncban.
- **Központi vezérlő**: ESP32-S3. Láncanként egy UART (TX ki, RX a VISSZA érről), így marad kapacitás kamerára és egyéb feladatokra.
- **Gömb**: Ø ~32 cm, 12 egyforma héjszelet (6 alsó a lábszárakon, 6 felső a nyitószervókon).
- **Táp**: 2S LiPo (4000–5000 mAh, ≥30C), láncanként egy 6,0–6,5 V-os, kb. 10 A-es UBEC (a gyári szervók nem bírják a 8,4 V-ot).
- **IMU**: ICM-42688-P (6 tengely, SPI).

## Mappák

| Mappa | Tartalom |
|---|---|
| [docs/lanc-protokoll.md](docs/lanc-protokoll.md) | Lánc-protokoll: kábelezés, keretek (MOVE, REG, ENUM), regisztertábla, LED-színkód |
| [docs/szervopanel.md](docs/szervopanel.md) | Lánc-kiegészítő modul: alkatrészek, lábkiosztás, táp, bekötés a gyári szervóhoz |
| [docs/mechanika.md](docs/mechanika.md) | Szervóválasztás, lábméretek, gömb, héjnyitó mechanizmus |
| [firmware/servo](firmware/servo) | CH32V003F4U6 firmware (VS Code + PlatformIO) |
| [firmware/master/HexMaster](firmware/master/HexMaster) | ESP32-S3 program (Arduino IDE): lánc-teszt, beállítás, lábkinematika |
| [hardware/servo-board](hardware/servo-board) | A kiegészítő modul KiCad kapcsolási rajza, PDF, saját szimbólumok |
| [mechanics](mechanics) | SolidWorks-makrók (.swb): héjszelet, szervótest, lábszakasz, héjnyitó konzol |

## Állapot

| Rész | Állapot |
|---|---|
| Koncepció, lánc-protokoll, modulterv | kész (3. változat: kiegészítő modul gyári szervóhoz) |
| Modul firmware | lefordul (8,0 KB flash, 0,7 KB RAM); a lánc-protokoll PC-s szimulációban 3 modulon ellenőrizve, hardveren még nem tesztelt |
| Mester program | lánc-változat, hardveren még nem tesztelt |
| KiCad kapcsolási rajz és NYÁK | 3.2 változat: rajz és 26 × 11 mm-es, 4 rétegű NYÁK kész, DRC hibamentes, Gerber a `gyartas` mappában ([hardware/servo-board](hardware/servo-board)) |
| KiCad NYÁK | következő lépés |
| Mechanika (SolidWorks) | első makrók kész, SolidWorksben még nem futtatva |

## Első lépések

1. **Szervó előkészítése:** nyisd ki az alsó fedelet, forrassz egy vékony vezetéket a potméter középső lábára (csúszka), és vezesd ki. Mérd meg, milyen feszültség van a potméter két végén (ebből derül ki, kell-e `POT_REF = 1`).
2. **Táp:** láncanként egy 6,0–6,5 V-os UBEC.
3. **Modul firmware:** VS Code + PlatformIO, `firmware/servo` mappa, `ds3218` vagy `mg996r` környezet, feltöltés WCH-LinkE programozóval (SWIO).
4. **Mester:** Arduino IDE, `firmware/master/HexMaster/HexMaster.ino`, alaplap: ESP32S3 Dev Module. Soros monitor: 115200, „Új sor”.
5. **Lánc bekötése:** ESP32 TX (GPIO17) → 100 Ω → az első modul SH csatlakozójának DATA ere (3), RX (GPIO18) ← VISSZA ér (2), GND (1). A tápot vastag vezeték viszi a V+ / GND padokra. Az utolsó modul KI csatlakozójába lezáró SH dugó (2–3 összekötve). A modulok LED-je kéken villog, amíg nem kapnak keretet.
6. **Élesztés:** `felsorol` → (a LED-ek zölden pulzálnak) → `azonosit 0` → `mozgat 0 0 500` → `kalibral 0` → `mozgat 0 30 500` → `allapot`.
7. **Középállás:** ha a 0° mechanikailag nem középen van, `kozep 0 <µs>` (pl. 1480), majd újra `kalibral 0`.
8. **Sorrend:** a szervókra a láncbeli helyükkel hivatkozunk (0 = első). Lábanként csípő, comb, lábszár sorrendben fűzd őket, így a `lab` parancs közvetlenül használható.

## Ellenőrizendő élesztés előtt

- LED: XL-1615RGBC-RF (LCSC C965840, közös anód), nem a -2812B címezhető változat.
- A potméter feszültsége a csúszkán max. ~6,6 V lehet (100k/100k osztó).
- Hogy a választott szervó elfogadja-e a 3,3 V-os vezérlőjelet (a legtöbb igen).
- A beállítások flash-címe (`SETTINGS_FLASH_ADDR`) és a CH32V003 törlési egysége.
- Az RGB LED footprintje és lábsorrendje (A, R, G, B) a választott típushoz, valamint a három LED-ellenállás értéke a nyitófeszültségekhez.
