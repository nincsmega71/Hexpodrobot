# Lánc-protokoll

A szervók kiegészítő moduljai ([leírás](szervopanel.md)) WS2812-szerű láncba vannak fűzve, de az adat körbe is ér. Minden modul leveszi a saját parancsát, a keret végére fűzi a saját állapotát, és továbbküldi a következőnek. Az utolsó modul kimenetén lévő lezáró a jelet a kábel átmenő visszatérő erére köti, így az eredmény visszajut a vezérlőhöz.

![Lánc-topológia](img/lanc-topologia.svg)

- **Egyforma modulok, egyforma firmware:** a modulnak nincs beállított címe, a helye a láncban adja a címét.
- **Visszajelzés:** pozíció, áram, feszültség, hőmérséklet és hibák minden modultól, minden keretben.
- **Fizikai réteg:** UART, 3,3 V-os logika, **1 Mbit/s, 8N1**, pont–pont szakaszok (DATA BE → MCU → DATA KI). A modul minden bájtot újragenerál.
- **Késleltetés:** modulonként kb. 1 bájtnyi (10 µs).

## Csatlakozás

A jel és a táp külön úton megy:

- **Jel:** minden modulon két **JST SH 1,0 mm-es, 3 pólusú** csatlakozó van (J1 = BE, J6 = KI).
- **Táp:** a végeken 2–2 nagy forrpad van (J7/J8 = V+ és GND BE, J9/J10 = V+ és GND KI). Ide vastag, 18–20 AWG-s vezeték kerül, ami modulról modulra fut tovább.

| SH láb | BE (J1) | KI (J6) |
|---|---|---|
| 1 | GND (jel-referencia) | GND |
| 2 | VISSZA (átmenő) | VISSZA (átmenő) |
| 3 | DATA BE → PD6 (RX) | DATA KI ← PD5 (TX) |

- A VISSZA ér a modulon csak átmegy, a 2. lábak végig össze vannak kötve.
- **Lezáró:** az utolsó modul KI csatlakozójába egy SH dugó kerül, amiben a 2. és 3. ér össze van kötve.
- **Vezérlő oldal:** ESP32-S3 TX → 100 Ω → az első modul 3. ere (DATA), RX ← 2. ér (VISSZA), GND ← 1. ér.
- **Miért külön a táp:** az SH lábanként kb. 1 A-t bír, a láncon viszont elakadásban 10 A fölötti áram is folyhat. A vastag táp-GND viszi a szervóáramot, az SH GND ere csak jel-referencia. A kettő a modulon össze van kötve.

## Keretformátum

```
A5  TYPE  [fejléc]  [törzs]  CHK
CHK = ~(TYPE + fejléc + törzs) & 0xFF      (az A5 nem számít bele)
```

Minden modul újraszámolja a fejlécet és a CHK-t. Ha a bejövő keret CHK-ja hibás, a modul **szándékosan hibás** CHK-t küld tovább (a jó érték XOR 0x5A), így a hiba nem tűnik el a lánc végére. Ha egy kereten belül 2 ms-ig nem jön bájt, a modul eldobja a félbemaradt keretet.

### 0x01 MOVE – parancs mindenkinek, állapot mindenkitől

```
A5 01 NC NS  [NC × parancs (5 B)]  [NS × állapot (8 B)]  CHK
```

A vezérlő `NC` = szervók száma, `NS` = 0 értékkel küldi. Minden modul:
1. kiveszi az első parancsot (NC − 1),
2. a többit változatlanul továbbítja,
3. a végére fűzi a saját állapotát (NS + 1).

Ha NC = 0, a modul nem kap parancsot (állapotában `SI_NO_CMD`), de az állapotát így is hozzáfűzi. A vezérlőhöz `NC = 0, NS = lánchossz` érkezik vissza, az állapotok láncsorrendben.

**Parancs (5 bájt)**

| Bájt | Tartalom |
|---|---|
| 0 | Flag-ek: bit0 impulzus be („nyomaték”), bit1 azonosítás (fehér LED), bit2 hibák törlése |
| 1–2 | Célpozíció, 0,1° (int16) |
| 3–4 | Mozgásidő, ms (uint16, 0 = max. sebesség) |

A nyomaték csak akkor kapcsol be, ha nincs nyomatékot leállító hiba. Hiba után a vezérlőnek egy keretben a bit2-t (hibatörlés) is küldenie kell. A célt a modul csak akkor számolja újra, ha a pozíció vagy a mozgásidő változott.

**Állapot (8 bájt)**

| Bájt | Tartalom |
|---|---|
| 0–1 | Aktuális pozíció a potméterből, 0,1° (int16) |
| 2–3 | Szervóáram a söntről, mA (int16) |
| 4 | Szervótáp, 0,1 V |
| 5 | 0 (fenntartva) |
| 6 | Hibabitek (lásd lent) |
| 7 | Info: bit0 mozog, bit1 nyomaték be, bit2 az előző keret hibás volt, bit3 figyelmeztetés, bit4 nem kapott parancsot |

**Példa:** 3 szervó. Az 1. modul +45,0°-ra 500 ms alatt (nyomaték be), a 2. modul −30,0°-ra (nyomaték be + azonosítás), a 3. modul +90,0°-ra.

```
A5 01 03 00  01 C2 01 F4 01  03 D4 FE 00 00  01 84 03 00 00  E5
```

Ez a keret PC-s szimulációban három modulon átfutott: a visszaérkező keret `A5 01 00 03` kezdetű, és a három állapotot láncsorrendben tartalmazza.

### 0x02 REG – regiszter olvasása vagy írása egy modulon

```
A5 02 HOP OP ADDR LEN [LEN × adat, ha írás] RESP [ERR + LEN × adat, ha olvasás] CHK
```

| Mező | Jelentés |
|---|---|
| HOP | Hányadik modul (0 = első). Minden modul eggyel csökkenti; akinél 0, az a cél, és 0xFF-re (kész) állítja. 0xFE = írás minden modulra. |
| OP | 0 = olvasás, 1 = írás |
| ADDR, LEN | Regisztercím és hossz (max. 32 bájt) |
| RESP | A vezérlő 0-val küldi. A cél modul 1-re állítja, és utána fűzi az ERR bájtot (olvasásnál az adatot is). |

A cél modul csak akkor hajtja végre az írást, ha a keret CHK-ja helyes. Beállítás-regiszter (0x00–0x27) írása után a vezérlő tartson 0,4 s szünetet a MOVE keretekben. A modul ilyenkor menti a beállítást a flash-be, ami kikapcsolt nyomatékot és legalább 50 ms keretmentes időt igényel.

### 0x03 ENUM – felsorolás

```
A5 03 COUNT CHK
```

A vezérlő COUNT = 0-val küldi. Minden modul eggyel növeli, és a kapott értéket (a saját helyét) eltárolja a 0x05 regiszterben. A visszaérkező COUNT a lánc hossza.

## Időzítés (24 szervó, 1 Mbit/s)

| Lépés | Bájt | Idő |
|---|---|---|
| MOVE ki (24 × 5 B + 5) | 125 | 1,25 ms |
| A lánc késleltetése (24 modul × ~1 bájt) | – | ~0,25 ms |
| MOVE vissza (24 × 8 B + 5) | 197 | 1,97 ms |
| **Egy teljes kör** | | **kb. 2–3,5 ms** (a ki- és bemenő adat részben átfedi egymást) |

A HexMaster 50 Hz-en (20 ms-onként) küld MOVE keretet. A modulok watchdogja 200 ms keret nélkül kikapcsolja a nyomatékot.

## Regisztertábla

A 0x00–0x27 tartomány beállítás (flash-be mentve), a 0x28-tól kezdődő futásidejű (RAM). Beállítást csak kikapcsolt impulzusnál lehet írni.

| Cím | Méret | Név | Hozzáférés | Egység | Alapérték |
|---|---|---|---|---|---|
| 0x00 | 2 | Modellszám | R | – | 0x0301 = DS3218, 0x0302 = MG996R |
| 0x02 | 1 | Firmware-verzió | R | – | 3 |
| 0x05 | 1 | Hely a láncban | R | 0 = első, 0xFF = még nincs felsorolva | – |
| 0x06 | 1 | Baud-kód | RW | 0 = 1 Mbit/s, 1 = 500 kbit/s | 0 |
| 0x08 | 2 | Min. szög | RW | 0,1° | −1350 |
| 0x0A | 2 | Max. szög | RW | 0,1° | +1350 |
| 0x0C | 2 | Potméter-nullpont | RW | ADC-összeg (0…16368) | kalibrálással |
| 0x0E | 1 | Irány | RW | 0 / 1 (az impulzus és a pozíció előjele) | 0 |
| 0x10 | 2 | Középimpulzus | RW | µs, a 0°-hoz tartozó impulzus | 1500 |
| 0x12 | 2 | Impulzus-meredekség | RW | µs / 100° | 741 (270°-os szervó: 500–2500 µs) |
| 0x14 | 2 | PWM-frekvencia | RW | Hz, 50–333 | 50 |
| 0x16 | 1 | Potméter-referencia | RW | 0 = abszolút, 1 = a szervótáphoz arányos | 0 |
| 0x18 | 2 | Áramkorlát | RW | mA | 2500 |
| 0x1A | 1 | Elakadási idő | RW | 10 ms (ennyi ideig tartó túláram = hiba) | 50 |
| 0x1B | 1 | Watchdog | RW | 10 ms (0 = ki) | 20 |
| 0x1C | 2 | Potméter-skála | RW | 0,1° a teljes ADC-tartományra, **előjeles** | kalibrálással |
| 0x28 | 1 | Impulzus be | RW | 0 / 1 (a MOVE keret felülírja) | 0 |
| 0x29 | 1 | Azonosító LED | RW | 1 = fehér villogás | 0 |
| 0x2A | 2 | Célpozíció | RW | 0,1° | – |
| 0x2C | 2 | Mozgásidő | RW | ms | 0 |
| 0x2E | 2 | Max. sebesség | RW | °/s (0 = korlátlan) | 0 |
| 0x30 | 2 | Kiadott impulzus | R | µs (0 = nincs) | – |
| 0x32 | 2 | Potméter nyers értéke | R | ADC-összeg (kalibráláshoz) | – |
| 0x38 | 2 | Aktuális pozíció | R | 0,1° | – |
| 0x3A | 2 | Aktuális sebesség | R | °/s | – |
| 0x3C | 2 | Szervóáram | R | mA | – |
| 0x3E | 1 | Szervótáp | R | 0,1 V | – |
| 0x3F | 1 | Fenntartva | R | 0 | – |
| 0x40 | 1 | Hibabitek | R | lásd lent | – |
| 0x41 | 1 | Mozgásban | R | 0 / 1 | – |

**Impulzus:** `impulzus = középimpulzus + szög × meredekség / 1000` (a szög 0,1°-ban, irány = 1 esetén előjelváltással), 500–2500 µs közé vágva. A modul a célt a mozgásidő vagy a max. sebesség szerint, ezredmásodpercenként lépteti, így a gyári szervó egyenletesen mozog.

**Pozíció:** `pos = (potméter − nullpont) × skála / 16368`, irány = 1 esetén előjelváltással. A HexMaster `kalibral` parancsa a szervót −45°, +45° és 0° állásba küldi, és ebből számolja a nullpontot és a skálát, így a visszamért pozíció a kiadott impulzushoz igazodik.

## Hibabitek

| Bit | Jelentés | Mit csinál a modul |
|---|---|---|
| 0 | Szervótáp a tartományon kívül (4,8–7,4 V) | Impulzus ki |
| 1 | Célpozíció a szöghatáron kívül | Levágja a határra |
| 2 | (nem használt) | – |
| 3 | Érvénytelen cím vagy hossz, vagy beállítás írása bekapcsolt impulzusnál | Parancs eldobva |
| 4 | Hibás ellenőrzőösszeg | Parancs eldobva |
| 5 | Túlterhelés vagy elakadás: az áram az elakadási időnél tovább a korlát felett | Impulzus ki |
| 6 | Ismeretlen művelet | Parancs eldobva |
| 7 | Lejárt watchdog (nem jött keret) | Impulzus ki |

A leállító hibák (0, 5, 7) addig maradnak, amíg a vezérlő MOVE keretben hibatörlést (bit2) nem küld.

## Állapot-LED (RGB)

| Szín | Jelentés |
|---|---|
| Fehér villog (4 Hz) | Azonosítás a vezérlő parancsára |
| Piros folyamatos | Leállító hiba (túlterhelés / elakadás, szervótáp, watchdog) |
| Piros villog (2 Hz) | 200 ms óta nincs keret, vagy hibás volt az utolsó keret |
| Lila | Beállítás: REG keret érte a modult az utolsó 1 s-ban |
| Sárga | Figyelmeztetés: szervótáp 5,6 V alatt, áram a korlát 80%-a felett, szöghatár |
| Zöld folyamatos | Kapja a kereteket, impulzus bekapcsolva |
| Zöld pulzál (2 s) | Kapja a kereteket, impulzus kikapcsolva |
| Kék villog (1 Hz) | Bekapcsolás óta még nem jött keret |

**Hibakeresés:** ha egy modul meghibásodik, előtte minden LED zöld, a hibás modul sötét vagy kék, utána minden LED piros villog. Ránézésre látszik, hol szakadt meg a lánc.
