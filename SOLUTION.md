# SOLUTION – vysvetlenie implementácie

Tento dokument vysvetľuje, **čo** program robí, **ako** je implementovaný a **prečo** je to tak.
Ide o ukážkové riešenie zadania *MISSION CONTROL – Simulátor vesmírnej výpravy*.
Celý program je v jedinom súbore [`src/main.c`](src/main.c), podľa požiadavky zadania.

---

## 1. Prehľad

Program je konzolová aplikácia v jazyku C17. Na vstupe dostane parametre misie ako pomenované
argumenty, postupne simuluje dni a vypisuje denné reporty. Po skončení vždy vypíše záverečnú
štatistiku. Nepoužíva súbory ani sieť – pracuje iba s argumentmi a so vstupom od používateľa.

Podporované sú tri výsledky misie:

1. **úspešne dokončená** – odsimulovali sa všetky plánované dni,
2. **predčasne ukončená posádkou** – používateľ odpovedal `n` alebo sa skončil vstup,
3. **zlyhanie pre nedostatok zásob** – pred začiatkom dňa nebolo dosť jedla alebo kyslíka.

---

## 2. Kompilácia a spustenie

```bash
gcc -std=c17 -o bin/mission -Wall -Wextra src/main.c
./bin/mission --help
./bin/mission --crew 2 --days 3 --food 6 --oxygen 12
./bin/mission --crew 2 --days 3 --food 6 --oxygen 12 --non-interactive
```

Projekt obsahuje aj `CMakeLists.txt`, takže sa dá zostaviť aj cez CMake. Rozhodujúci je však
postup zo zadania s `gcc`.

---

## 3. Rozdelenie programu do funkcií

Program má 9 vlastných funkcií (zadanie žiada aspoň 5 vrátane `main`). Každá funkcia má jeden
jasný účel, aby `main` neobsahoval celú logiku:

| Funkcia | Význam |
|---|---|
| `print_help` | vypíše nápovedu vrátane slova `Help` / `Pomoc` |
| `print_header` | vypíše úvodné informácie o misii (posádka, dni, búrka, režim) |
| `print_day_report` | vypíše report jedného úspešne dokončeného dňa |
| `ask_continue` | načíta odpoveď `y/n`, ošetrí neplatný vstup aj koniec vstupu |
| `print_summary` | vypíše záverečnú štatistiku a stav misie |
| `check_required` | overí, či boli zadané všetky povinné argumenty |
| `resolve_storm` | vyrieši deň slnečnej búrky (žiadna / zadaná / náhodná) |
| `run_mission` | odsimuluje celú misiu a zavolá reporty a štatistiku |
| `main` | spracuje argumenty, overí ich a spustí simuláciu |

**Prečo práve takto:** výpis, validácia, simulácia a načítanie vstupu sú oddelené, takže sa
dajú čítať a opravovať nezávisle. Napríklad zmenu formátu reportu netreba hľadať v celom
programe, stačí upraviť `print_day_report`.

### Prečo ostáva spracovanie argumentov v `main`

Pomocná funkcia na spracovanie argumentov by musela dostať `argv` (teda pole/pointer), čo
táto verzia riešenia nepripúšťa. Preto `main` obsahuje cyklus cez `argv`, ale samotnú simuláciu
už len volá. Jediné pole/pointer v programe je `char *argv[]` v signatúre `main`, ktoré
vyžaduje štandard C – bez neho by sa argumenty programu nedali načítať.

---

## 4. Spracovanie argumentov

### 4.1 Poradie argumentov

Program prechádza `argv` od indexu 1 po `argc - 1`. Každý argument sa porovná cez `strcmp`
s podporovanými názvami. Preto nezáleží na poradí:

```bash
./bin/mission --non-interactive --oxygen 12 --days 3 --crew 2 --food 6
```

funguje rovnako ako verzia v poradí zo zadania.

### 4.2 Povinné argumenty a duplicity

Pre každý argument existuje príznak (`crew_set`, `days_set`, …), ktorý sa nastaví po prvom
výskyte. Ak sa argument objaví druhýkrát, program vypíše chybu a skončí s kódom `1`.
Po prejdení všetkých argumentov `check_required` overí, že nezostal žiadny povinný argument
bez hodnoty.

### 4.3 Hodnota musí nasledovať za argumentom

Pri argumentoch s hodnotou program overí `i + 1 < argc`. Ak hodnota chýba, vypíše
`CHYBA: Argument --crew nema hodnotu.` a skončí. Hodnota sa následne spracuje a index sa
posunie (`i++`), aby sa nepovažovala za samostatný argument.

### 4.4 Overenie čísla

Číslo sa overuje ručne, bez `strtol`, `sscanf` a bez pomocných polí:

1. cyklus prejde znaky hodnoty, kým sú to číslice `0`–`9`,
2. musí nastať koniec reťazca (`'\0'`), aspoň jedna číslica a najviac 7 číslic,
3. až potom sa zavolá `atoi`,
4. výsledok sa overí voči povolenému rozsahu.

Prečo limit 7 číslic: najväčšia povolená hodnota je `1000000`, teda 7 číslic. Kratší limit
zároveň bráni pretečeniu `int` pri `atoi`. Nevýhodou je, že číslo s viac než 7 znakmi a
vedúcimi nulami (napr. `00000005`) sa zamietne – pri bežnom používaní to nevadí.

Na rozlíšenie „hodnota sa nepodarila načítať“ od „hodnota je mimo rozsahu“ sa používa
sentinel `-1`. Ten je mimo všetkých povolených rozsahov (najmenšie povolené číslo je `0`),
takže obe chyby sa dajú vyhodnotiť jednou podmienkou a jednou zrozumiteľnou hláškou.

### 4.5 Slnečná búrka

`--solar-storm` má voliteľnú hodnotu. Program sa pozrie na nasledujúci token:

- ak existuje a **nezačína** na `--`, berie ho ako číslo dňa a overí rozsah `1..365`,
- inak (chýba alebo nasleduje ďalší prepínač) nastaví `storm_day = -1`, čo znamená
  „vyber deň náhodne“.

Neskôr `resolve_storm` overí, či zadaný deň neprekračuje počet dní misie, a prípadne vygeneruje
náhodný deň. Keďže `0` znamená „žiadna búrka“, chyba vráti samostatný kód `-2`.

### 4.6 `--help`

Ak sa `--help` nachádza kdekoľvek medzi argumentmi, program vypíše nápovedu a skončí s kódom
`0`. Robí to ešte pred validáciou ostatných argumentov, pretože nápoveda má používateľovi
pomôcť práve vtedy, keď si nie je istý syntaxou.

### 4.7 Neznámy argument

Neznámy token (napr. `--foo` alebo `abc`) vypíše chybu a vráti `1`. Program tak nikdy ticho
nezignoruje preklep v argumente.

---

## 5. Simulácia misie

Simuláciu vykonáva `run_mission`. Pre každý deň `1..days` platí:

| Deň | Jedlo | Kyslík |
|---|---:|---:|
| bežný | `crew` | `crew * 2` |
| slnečná búrka | `crew` | `crew * 4` |

Búrka nemení spotrebu jedla. Deň búrky sa zistí porovnaním `day == storm_day`.

### 5.1 Kontrola pred odpočtom

Najdôležitejšie pravidlo zo zadania: **najprv sa overí, či zásoby na celý deň stačia, až potom
sa odpočítava.** Ak zásoby nestačia:

- deň sa **nezapočíta** do `completed_days`,
- spotreba sa **neodpočíta**,
- vypíše sa číslo dňa a chýbajúci zdroj (jedlo, kyslík alebo oba),
- simulácia sa ukončí ako zlyhanie.

Preto sa napríklad pri `--food 1 --crew 2` nespotrebuje ani tá jedna jednotka jedla, ktorá
ostala – neúplný deň sa nepočíta.

### 5.2 Priebeh cyklu

1. vypočíta sa potreba jedla a kyslíka,
2. skontrolujú sa zásoby,
3. ak sú dostatočné, odpočítajú sa a `completed_days++`,
4. vypíše sa denný report,
5. ak to nie je posledný deň a ide o interaktívny režim, program sa opýta na pokračovanie.

Po poslednom dni sa už nepýta – misia je dokončená. V režime `--non-interactive` sa otázka
nezobrazí nikdy.

### 5.3 Stavy a ich priorita

- Ak nastalo zlyhanie zásob → `ZLYHANIE - NEDOSTATOK ZASOB`.
- Inak, ak používateľ ukončil simuláciu → `PREDCASNE UKONCENA POSADKOU`.
- Inak → `USPESNE DOKONCENA`.

Stav sa určuje po skončení cyklu, aby bol vždy presne jeden výsledok. Zásoby minuté presne na
konci posledného dňa nie sú zlyhanie – rozhoduje počet dokončených dní.

---

## 6. Interaktívny režim

`ask_continue` používa `getchar`, aby nepotreboval pole pre celý riadok:

1. vypíše otázku `Pokracovat na dalsi den? [y/n]: `,
2. prečíta prvý znak,
3. zvyšok riadku zahodí (aby ďalšia otázka nečítala starý vstup),
4. `y`/`Y` → `1`, `n`/`N` → `0`,
5. iný znak → upozornenie a návrat `2`; `run_mission` otázku zopakuje,
6. `EOF` (napr. vstup sa skončil) → `-1`; simulácia sa bezpečne ukončí ako predčasne
   ukončená posádkou.

Výnimka `EOF` je dôležitá pri presmerovaní vstupu alebo v testoch, kde po poslednej odpovedi
už žiadny vstup nepríde. Program nesmie zostať visieť ani spadnúť.

---

## 7. Záverečná štatistika

`print_summary` vypíše:

- stav misie,
- `Dokoncene dni: X/Y`,
- úspešnosť podľa vzorca `X / Y * 100` na dve desatinné miesta (`%.2f%%`),
- počiatočné, spotrebované a zostávajúce jedlo,
- počiatočné, spotrebované a zostávajúce kyslík.

Spotrebované množstvo sa počíta ako `počiatočné - zostávajúce`. Vďaka tomu sa do spotreby
nedostane neúspešný deň, ktorý sa vôbec neodpočítal. Percento sa počíta z celých dokončených
dní, takže pri zlyhaní alebo predčasnom ukončení prirodzene vyjde menej ako 100 %.

---

## 8. Návratové kódy

| Situácia | Kód |
|---|---:|
| úspešná misia | `0` |
| misia ukončená posádkou | `0` |
| zlyhanie pre nedostatok zásob | `0` |
| zobrazenie nápovedy | `0` |
| chýbajúci/neplatný/duplicitný/neznámy argument | `1` |

Nedostatok zásob nie je chyba argumentov – je to platný výsledok simulácie, preto program
vypíše štatistiku a vráti `0`. Chyby v argumentoch naopak vracajú `1`.

---

## 9. Náhodná slnečná búrka a determinizmus

Zadanie povoľuje `--solar-storm` bez hodnoty, pričom deň má byť náhodný. Zároveň ale žiada
deterministický výstup pri rovnakých argumentoch a odpovediach. Preto `resolve_storm` volá
`srand(2026)` s pevným seedom. Pre rovnaký počet dní tak vždy vyjde rovnaký deň búrky, ale
používateľ si ho nevyberá. Ak by sa použil čas (`time(NULL)`), výstup by bol pri každom
spustení iný, čo by odporovalo požiadavke na determinizmus.

---

## 10. Obmedzenia tejto verzie a štýl

Táto verzia je písaná jednoducho, ako riešenie na úrovni prvého ročníka:

- **žiadny `struct`** – stav misie tvoria obyčajné `int` premenné,
- **žiadne vlastné polia** – odpoveď sa čítava znak po znaku cez `getchar`,
- **žiadne vlastné pointery** – jediné `char *argv[]` je povinná signatúra `main`,
- **žiadne pokročilé funkcie** – používajú sa `printf`, `strcmp`, `atoi`, `rand`, `srand`,
  `getchar` a `fflush`.

Výstup je v slovenčine bez diakritiky. Je to zámer: rôzne terminály a testovacie nástroje
môžu pracovať s rôznym kódovaním a čistý ASCII sa neskomolí. Zadanie povoľuje slovenský alebo
anglický text.

---

## 11. Čo oproti šablóne opravuje

Pôvodná šablóna obsahovala iba:

- výpis jednoduchej nápovedy,
- ošetrenie `-h` / `--help`,
- nevyužitú funkciu `get_random_number`,
- `TODO` bez samotnej simulácie.

Toto riešenie dopĺňa a opravuje:

1. **spracovanie všetkých argumentov** vrátane voliteľných,
2. **validáciu** – chýbajúce hodnoty, nečíselné hodnoty, rozsahy, duplicity, neznáme argumenty,
3. **simuláciu po dňoch** so správnym poradím kontroly zásob a odpočtu,
4. **slnečnú búrku** vrátane náhodného dňa a deterministického výstupu,
5. **interaktívny režim** s opakovaním otázky a ošetrením `EOF`,
6. **`--non-interactive`** bez jedinej otázky,
7. **záverečnú štatistiku** a správne výsledné stavy,
8. **návratové kódy** – `0` pri platnom výsledku, `1` pri chybe argumentov,
9. **rozdelenie do funkcií** a čitateľné chybové hlášky,
10. odstránenie nevyužívanej pomocnej funkcie zo šablóny.

---

## 12. Manuálne overené prípady

Riešenie bolo overené spustením programu (bez automatických testov):

- `--help` – nápoveda obsahuje `Help`, kód `0`,
- úspešná misia `--crew 2 --days 3 --food 6 --oxygen 12 --non-interactive` – 3/3, 100.00 %,
- búrka v druhom dni – spotreba kyslíka 8 namiesto 4 a následné zlyhanie,
- interaktívne `y` a potom `n` – 2/3, 66.67 %, predčasné ukončenie,
- neplatná odpoveď pred `y` – otázka sa zopakuje,
- koniec vstupu (`EOF`) – bezpečné predčasné ukončenie,
- samotné `--solar-storm` bez hodnoty – deň sa vyberie náhodne (pri pevnom seede deterministicky),
- `--solar-storm` mimo počtu dní – chyba, kód `1`,
- chýbajúci, nečíselný, duplicitný a neznámy argument – chyba, kód `1`,
- nedostatok jedla aj kyslíka – vypíšu sa oba chybajúce zdroje a štatistika.
