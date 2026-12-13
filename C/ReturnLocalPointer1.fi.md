# ReturnLocalPointer1 – osoitin poistetun pinokehyksen muuttujaan

**Tiedosto:** `C/ReturnLocalPointer1.c`

## Mitä esimerkki näyttää

Funktio antaa kutsujalle osoittimen **omaan paikalliseen puskuriinsa**. Kun funktio palaa, sen pinokehys poistetaan, ja kutsujalle jää osoitin muistiin, jonka seuraava funktiokutsu käyttää uudelleen.

Kyse ei ole vuodosta vaan päinvastaisesta virheestä: muisti vapautuu liian **aikaisin**. Tämä on `LinkedListFree1`:n pinoversio.

- **A (turvallinen):** kutsuja omistaa puskurin (`greetingA`, `main`-funktion kehyksessä) ja antaa sen funktiolle täytettäväksi.
- **B (rikki):** funktio tallentaa oman `buffer`-muuttujansa osoitteen `*out`-parametriin.

## Muistikuva

```
main-funktion kehys                makeGreetingBroken-funktion kehys
┌────────────────────────┐        ┌──────────────────────────────┐
│ greetingB: ─────────┐  │ ◄──────┼─ out (= &greetingB)          │
└─────────────────────┼──┘        │ buffer[32]: "Hello, Masa!"   │
                      └───────────┼──►                           │
                                  └──────────────────────────────┘
                                   ↑ tämä kehys poistetaan, kun funktio palaa
```

## Signatuurin `const char **out` merkitys

C välittää parametrit **arvona** eli kopioina. Jotta funktio voi muuttaa kutsujan osoitinmuuttujaa, sen täytyy saada **muuttujan osoite**:
```c
const char *greetingB = NULL;
makeGreetingBroken("Masa", &greetingB);   // annetaan greetingB-muuttujan osoite
```
Funktion sisällä `*out = buffer;` kirjoittaa `greetingB`-muuttujaan. Funktio ei muuta `greetingB`-muuttujan **sijaintia**, vaan sen **sisältöä**, joka on osoite.

## Miksi A on turvallinen, vaikka `greetingA` on myös pinossa

Molemmat puskurit ovat pinossa. Ratkaisevaa on, **kenen kehyksessä** muuttuja on ja elääkö se kehys vielä, kun osoitinta käytetään:
- `greetingA` on `main`-funktion kehyksessä, joka elää koko ohjelman ajan.
- `buffer` on `makeGreetingBroken`-funktion kehyksessä, joka katoaa heti funktion palatessa.

Osoittimen pinomuuttujaan saa antaa vain sellaiselle, joka elää lyhyemmän ajan kuin muuttuja itse.

Kun `main` antaa taulukon `greetingA` funktiolle, taulukko muuttuu osoittimeksi ensimmäiseen alkioonsa (*array-to-pointer decay*). Koko katoaa matkalla, joten se annetaan erikseen (`sizeof greetingA`).

## Sama virhe, eri oireet

| Build | B:n tuloste "after other call" |
|---|---|
| ASan (AddressSanitizer) | Pysähtyy jo ensimmäiseen lukuun: `stack-use-after-return`, ja raportti nimeää muuttujan `'buffer'` |
| `-O0` | `XXXXXXXX...`: `otherWork()` kirjoitti vanhan kehyksen päälle |
| `-O2` | `Hello, Masa!`: virhe on olemassa, mutta ei näy |

Valgrind raportoi tämän muodossa `Conditional jump or move depends on uninitialised value(s)`, koska se merkitsee palanneen funktion pinoalueen määrittelemättömäksi.

## Esimerkin tekniset yksityiskohdat

- **`detect_stack_use_after_return=1`** tarvitaan, jotta ASan tunnistaa palanneen funktion muuttujien käytön.
- **`otherWork()`** on mikä tahansa tavallinen funktiokutsu, joka käyttää samaa pinoaluetta. `memset` täyttää sen X-kirjaimilla.
- **`volatile`** estää optimoijaa poistamasta `memset`-kutsua. Ilman sitä `-O2`-tasolla `otherWork`-funktiosta jää jäljelle pelkkä `ret`, koska taulukkoon kirjoittamista ei lueta koskaan (*dead store elimination*).
- **Miksi osoite annetaan parametrin kautta eikä `return buffer;`-lauseella:** suoran palautuksen GCC tunnistaa, varoittaa (`-Wreturn-local-addr`) ja palauttaa tarkoituksella `NULL`:n. GCC 12 ja uudemmat varoittavat myös parametrin kautta tehdystä versiosta (`-Wdangling-pointer`), mutta GCC 9 ei varoita.

## Yleisperiaate

Osoitin paikalliseen muuttujaan ei saa elää kauemmin kuin funktio. Anna kutsujan tarjota muisti, tai varaa se kekoon, jolloin kutsujan pitää vapauttaa se.
