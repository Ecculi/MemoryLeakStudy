# MemoryRegions1 – static, pino ja keko

**Tiedosto:** `C/MemoryRegions1.c`

## Mitä esimerkki näyttää

Tämä ei ole vuotoesimerkki, vaan koko repon perusta: se näyttää, **missä** muisti on ja **kuinka kauan** se elää. Vuodot syntyvät aina keossa, joten muistialueiden ero kannattaa ymmärtää ennen muita esimerkkejä.

| Alue | Mitä siellä on | Elinikä | Kuka vapauttaa |
|---|---|---|---|
| **static** (`.data`, `.bss`, `.rodata`) | Globaalit muuttujat, `static`-muuttujat, merkkijonovakiot | Koko ohjelman ajan | Ei kukaan, sillä alue vapautuu ohjelman loppuessa |
| **pino** (stack) | Funktioiden paikalliset muuttujat | Funktiokutsun ajan | Automaattisesti funktion palatessa |
| **keko** (heap) | `malloc`-funktiolla varattu muisti | Kunnes kutsutaan `free` | Ohjelmoija |

## Ohjelman kolme osaa

**1) Osoitteet.** Koodi, `.rodata`, `.data` ja `.bss` ovat lähekkäin, koska lataaja sijoittaa ne ohjelmatiedostosta samaan muistikohtaan. Keko on erillään, ja pino on muistiavaruuden yläpäässä (`0x7ff...`). Osoitteet vaihtelevat joka ajossa ASLR:n (Address Space Layout Randomization) takia, mutta alueiden järjestys säilyy.

**2) `static` funktion sisällä.** `calls` kasvaa arvoihin 1, 2 ja 3, koska se on static-alueella ja säilyttää arvonsa kutsujen välillä. `local` on joka kutsulla 1, koska jokainen kutsu luo pinoon uuden kopion.

**3) Pinon kasvusuunta.** Jokainen rekursiotaso saa oman **pinokehyksen** (stack frame) ja oman `x`-muuttujan. Osoitteet pienenevät tasolta toiselle, koska pino kasvaa alaspäin x86-64- ja ARM-arkkitehtuureissa. Paluussa kehykset poistetaan käänteisessä järjestyksessä (taso 3, 2, 1). Tämä on LIFO-periaate (Last In, First Out).

## Rivi `int *onHeap = malloc(sizeof *onHeap);`

- `onHeap` itse on **pinossa** (8-tavuinen osoite).
- `malloc` varaa **keosta** tilan yhdelle `int`-luvulle ja palauttaa sen osoitteen.
- `sizeof *onHeap` on "sen koko, mihin `onHeap` osoittaa" eli `sizeof(int)`. `sizeof` ei suorita lauseketta, joten rivi on turvallinen, vaikka `onHeap`-muuttujalla ei vielä ole arvoa.

## `static`-sanan kaksi merkitystä C:ssä

- **Funktion sisällä** se muuttaa **elinikää**: muuttuja säilyy kutsujen välillä (`calls`).
- **Tiedostotasolla** se muuttaa **näkyvyyttä**: muuttuja näkyy vain tässä tiedostossa (`fileLocal`).

## Testauksessa tehdyt korjaukset

- **ASanin (AddressSanitizer) valepino:** ASan voi siirtää paikalliset muuttujat erilliseen valepinoon (fake stack), jolloin osoitteet kasvaisivat väärään suuntaan. `__asan_default_options` kytkee tämän pois.
- **`-O2`-optimointi** yhdisti rekursiiviset kutsut. `noinline`-määre ja rekursiivisen kutsun jälkeinen rivi varmistavat, että jokainen taso saa oman kehyksen.

## Yleisperiaate

Pinoon ja static-alueelle viitataan muuttujan nimellä tai osoittimella, mutta kekoon **vain osoittimella**, koska keon lohkolla ei ole nimeä. Kun viimeinen osoitin katoaa, keon lohkoon ei pääse enää koskaan, ja se on muistivuoto.
