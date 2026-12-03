```
================================================================================
   FLOCK_LIVE2  //  HEJNO POD PLANETÁRNÍMI PATRONY & 50 HZ FREKVENČNÍ FLUX
   2026-12-03 · permafrost / bazina · DISPLAY=:1 · 932×576 (φ = 1.618, P2D) · CC0 1.0 (Samizdat)
================================================================================
```

## O co tu běží

`flock_live2` je živý kreslící mechanismus v čistém **Processingu** (s přímým překladem přes `pp2c` do C/`processing.h` a Raylibu), kde se **512 autonomních botů** nepohybuje jen podle klasických Reynoldsových pravidel, ale dýchá podle dvou skutečných fyzikálních hodin flotily:

1. **Kontinentální elektrická síť 50 Hz (`/dev/shm/grid50.json`):**
   - Okamžitá odchylka (`drift_mhz`) a živý frekvenční flux (`|grid_drift_mhz - grid_base_mhz|`) bez jakéhokoliv směrového tahu do rohu `(0, 0)` přímo pohánějí **rychlost hejna** (`grid_speed_mul`) a **dramaticky mění poloměr steeringu od `5 px` až do `500 px`** (`nb_radius`, škálovaný přes `STEER_MIN * pow(STEER_MAX / STEER_MIN, grid_flux_norm)`).
   - Při klidné síti se částice stáhnou do mikroskopických osobních bublin (`5 px`); při frekvenčním vzruchu se jim zorné pole rozlije přes půl plátna (`500 px`).
2. **Živá Lagrangeova planetární mechanika (`/dev/shm/drkota_clock_status.json` z `lagrange_stream.py`):**
   - Každých 6 snímků čte skica reálné L4 úhly (`planets.*.l4_deg`), Fourierovy syntézy (`fourier_synthesis.*.val_mm`), polohu jehly (`pos_mm.{x,y,r}`) i aktuální násobič rychlosti hodin (`speed_multiplier`).
   - Poloha jehly posouvá společné **barycentrum** atraktorů, poloměr `r` dýchá rozsahem orbit a rychlost hodin utahuje nebo povoluje vazbu clusterů.
3. **Živý vítr z `boxC` (`/mnt/data/drkota_weather.json` přes `lagrange.py` / `lagrange-render.timer` + RTL-SDR stanice):**
   - Každých 48 snímků skica čte rychlost větru (`wind_kmh`), směr odkud vane (`wind_dir_deg`) a nárazy (`wind_gusts_kmh`).
   - Vektor vanutí (`wind_dir_deg + 180°`) unáší částice po plátně v cestujících vlnách poryvů; „plachtivost“ (`sail`) každého boida navíc závisí na jeho planetárních patronech (lehký Merkur a Mars ulétají s poryvy prudčeji, těžký Jupiter drží dráhu).
4. **Kofův asymptotický („logaritmický“) dojezd + černá tuš na bílém papíře (2007–2026):**
   - Cílová poloha `(tx, ty)` sbírá logaritmicky komprimované síly (`log(1 + l / cap)`) a viditelná stopa pera za ní dojíždí starým dobrým vzorcem z roku 2007 (`x += (tx - x) / eff_log`).
   - Černá tuš na bílém papírovém podkladu s jemným miznutím stopy (`BG_FADE = 6`), krytím a tloušťkou tahu modulovaným logaritmem okamžité rychlosti (`dyn = log(1 + ll * 2)`).

---

## Planetární patroni (1–3 planety na jednoho boida)

Každý z 512 botů dostane při zrodu **1, 2 nebo 3 planetární patrony** (zhruba 25 % čistých typů, 45 % dvojic, 30 % trojic) s normalizovanými vahami `pw1 + pw2 + pw3 = 1.0`. Jejich kombinace míchá povahu částice, rychlost, délku logaritmického dojezdu i směr orbitálního víru — a sousedé, kteří sdílejí alespoň jednoho patrona, mají **4× silnější vzájemnou afinitu** (`1.8` oproti `0.45`), zatímco hybridní jedinci splétají světelné mosty mezi clustery.

| # | Patron | Znak | Povaha v hejnu | `coh` | `ali` | `sep` | `spd` | `log` | Vír (`swirl`) |
|:-:|:---|:---:|:---|---:|---:|---:|---:|---:|---:|
| 0 | **Jupiter** | ♃ | Těžká gravitace, silná soudržnost, dlouhé táhlé oblouky | `1.60` | `1.00` | `0.70` | `0.85` | `1.50` | `+0.20` |
| 1 | **Saturn** | ♄ | Disciplinované zarovnání a prstencový orbitální vír | `1.10` | `1.70` | `1.10` | `0.95` | `1.30` | `+0.55` |
| 2 | **Země** | ♁ | Vyvážený domovský střed a klidný krok | `1.20` | `1.10` | `1.00` | `1.00` | `1.00` | `+0.25` |
| 3 | **Venuše** | ♀ | Harmonická přitažlivost, měkké odstupy, silné smyčky | `1.50` | `1.20` | `0.65` | `1.05` | `1.20` | `+0.75` |
| 4 | **Mars** | ♂ | Ostrá repulze, vysoká rychlost, krátké prudké výpady | `0.75` | `0.90` | `1.65` | `1.45` | `0.65` | `-0.45` |
| 5 | **Merkur** | ☿ | Rtuťovitá akcelerace, neklid a protisměrné kličky | `0.85` | `0.80` | `1.25` | `1.60` | `0.50` | `-0.75` |

---

## Ovládání & pipeline flotily

- **Mezerník (`SPACE`):** uloží jeden snímek `snap_####.png` přímo do složky skicy (`RENDER = false` při ladění nesype tisíce PNG).
- **Spuštění v Processingu 4.5.8 (na `permafrost` vždy na `:1`):**
  ```bash
  DISPLAY=:1 XAUTHORITY=/tmp/serverauth.E32LwDUUDb ~/bin/pp
  ```
- **Transpilace do C (`processing.h` + Raylib):**
  ```bash
  ~/bin/pp2c flock_live2.pde > flock_live2.c
  gcc -O2 -I/home/kof/src/processing.h -I/usr/include/freetype2 flock_live2.c \
    -L/usr/local/lib -Wl,-rpath,/usr/local/lib -lraylib -lfreetype \
    -lGL -lm -lpthread -ldl -lrt -lX11 -o /tmp/opencode/flock_live2
  ```
  *(Součástí vývoje bylo i doplnění nativního `JSONObject_getJSONObject` do `processing.h` a `pp2c`, takže vnořené JSON objekty jedou 1:1 v Java Processingu i v C.)*

---

## Kronika vzniku — noční výpis promptů (3. 12. 2026, 03:16–04:47 CET)

> *Takhle se mezi třetí a pátou ranní rodí živá skica: od prvního nástřelu přes vykopnutí zlodějské MAC adresy z `192.168.1.101` a přestěhování celého sdíleného `src` na rychlé SSD na `bazina` až po planetární patrony a 50Hz flux.*

1. **„Děláme Processing.“** — `03:16`
   *(Připomenutí kanonického řetězce `pp` → `pp2c` → `gcc` a sdílení přes `/mnt/data/src`.)*
2. **„Uprav `flock_live` a založ novou skicu `flock_live2`.“** — `03:18`
   *(Zrod základny `flock_live2` s čistým `loadJSONObject` a `randomSeed(36)`.)*
3. **„Jen jedna změna: `/mnt/data/src` je sice fajn, ale potřebuju to mít na rychlém SSD na `bazina` — musíme upravit mounty napříč celou flotilou a překopírovat tam `src`.“** — `03:21`
   *(Když `boxC` začal vracet NFS `Input/output error (5)`, padlo rozhodnutí přestěhovat celý 758MB archiv `src` na lokální ext4 SSD `bazina:/mnt/ssd/src`.)*
4. **„Rebootuju `boxC`.“** — `03:32`
5. **„Měl by být zpět.“** — `03:39`
   *(Odhalena IP kolize: `boxC` spadl na `.102`, protože `.101` ukradlo cizí WiFi zařízení `12:71:16:3e:cc:53`.)*
6. **„Dropni `192.168.1.101`.“** — `03:50`
7. **„…a vrať tam `boxC`.“** — `03:51`
8. **„Už tam je, ok.“** — `03:57`
   *(Celá flotila `permafrost`, `t520`, `phaser` i `boxC` úspěšně přepojena na `/mnt/data/src` ← `bazina:/mnt/ssd/src`.)*
9. **„Zatím to udělej bílé na černém a zkopíruj ze starých skic `logarithmic motion`.“** — `04:06`
   *(První přechod do temné komory a návrat k asymptotickému vzorci `x += (tx - x) / log_speed` z roku 2007.)*
10. **„Pusť `pp`.“** — `04:12`
11. **„`logarithmic dynamics`.“** — `04:12`
    *(Rozšíření o logaritmickou kompresi síly, rychlosti i jasu/šířky stopy.)*
12. **„Radši používej `:1`.“** — `04:16`
    *(Přepnutí na lokální GPU displej `permafrost` `:1` namísto `:10`.)*
13. **„Zatím ladíme, najdi `logaritmic dynamics`.“** — `04:24`
14. **„Renderovat zatím nemusíš.“** — `04:24`
15. **„Je tam `allSketches.txt`.“** — `04:26`
16. **„Nauč se od Kofa z historických skic, jak programuje, a ulož to do Processing skillů flotily.“** — `04:28`
    *(Destilace 766 skic z `allSketches.txt` a `~/src/2010` do `processing-tiny-graphics/SKILL.md`, synchronizace `sync-techne` na 4 uzly a zápis do `fleet-board learn`, plus `boolean RENDER = false;`.)*
17. **„Ladit: částice se kumulují do `(0, 0)` — potřebuju, aby poslouchaly 50Hz odchylky a reagovaly na to rychlostí.“** — `04:35`
    *(Odstraněn záporný DC tah z `drift_mhz` a zaveden bezsměrový násobič rychlosti `grid_speed_mul`.)*
18. **„Zařiď, aby mezerník uložil jeden snímek.“** — `04:37`
19. **„Přidej jemné mizení pozadí a víc přitažlivosti.“** — `04:41`
20. **„Frekvenční flux dramaticky rozhýbe steering — od `5 px` klidně až po `500 px`.“** — `04:42`
21. **„Mysli i na Lagrangeova data (měla by být na MCP) — můžou měnit clustering. Každý boid bude mít různé planetární ‚patrony‘ i kombinace více z nich a to změní způsob, jakým se chová. Vytvoř v té skice `README.md` se stylizovaným výpisem promptů v češtině.“** — `04:43–04:47`
22. **„Moc rychlé, ale ok — použij `P2D`.“** — `04:52`
23. **„Uprav rozměr okna na `932×576 px` (zlatý řez φ).“** — `04:52`
24. **„Sleduj vítr (měl by být na MCP) a přidávej na vanutí boidů.“** — `05:03`
25. **„Commituj a pushuj každou ze změn.“** — `05:04`
26. **„Může být na `boxC`, tam běží měření teplot.“** — `05:05`
27. **„Vrať černou na bílé.“** — `05:06`
    *(Všechny repozitáře zapsány a pushnuty, vítr z `boxC` proudí přes `/mnt/data/drkota_weather.json` do plachet boidů a tuš je zpátky černá na bílém plátně `932×576` v `P2D`.)*

---

`--τέχνη & kof`
