# HeapMemoryLeak1 – unohtunut `delete`

**Tiedosto:** `CPP/HeapMemoryLeak1.cpp`

## Mitä esimerkki näyttää

Kaksi funktiota varaa kumpikin yhden kokonaisluvun kekoon:

- `leaks()` varaa luvun raa'alla `new`-operaattorilla eikä vapauta sitä. Muisti vuotaa.
- `doesNotLeak()` varaa luvun `std::make_unique`-funktiolla. Muisti vapautuu automaattisesti.

Tämä on muistivuodon perustapaus, ja muut esimerkit rakentuvat sen päälle.

## Miksi vuoto syntyy

```cpp
void leaks() {
    int* number = new int(123);   // 1) kekoon varataan 4 tavua, osoite tallennetaan number-muuttujaan
    ...
    //delete number;              // 2) vapautus puuttuu
}                                 // 3) number on pinossa ja katoaa funktion lopussa
```

1. `new int(123)` varaa **keosta** 4 tavua ja palauttaa niiden osoitteen.
2. Osoite tallennetaan muuttujaan `number`, joka on **pinossa**.
3. Kun funktio palaa, sen pinokehys poistetaan ja `number` katoaa.
4. Keon 4 tavua jäävät varatuiksi, mutta **mikään osoitin ei enää osoita niihin**. Niitä ei voi vapauttaa enää koskaan.

```
ennen paluuta                         paluun jälkeen
PINO           KEKO                   PINO           KEKO
number ──────► [123]                  (kehys poissa)  [123]  ← ei osoitinta: VUOTO
```

## Miksi `doesNotLeak()` ei vuoda

`std::unique_ptr` on olio, joka sijaitsee pinossa. Kun funktio palaa, sen **destruktori** ajetaan automaattisesti, ja destruktori kutsuu `delete`-operaattoria. Vapautus on siis sidottu pinomuuttujan elinikään. Tätä periaatetta kutsutaan nimellä RAII (Resource Acquisition Is Initialization).

## Mitä ASan näyttää

ASan (AddressSanitizer) raportoi ohjelman lopussa:

```
Direct leak of 4 byte(s) in 1 object(s) allocated from:
    #1 ... in leaks() HeapMemoryLeak1.cpp:<rivi, jolla on new int(123)>
```

- **4 tavua** on yhden `int`-luvun koko.
- **Direct leak** tarkoittaa, ettei lohkoon osoita mikään, ei edes toinen vuotanut lohko.
- Raportti kertoo rivin, jolla muisti **varattiin**, ei sitä kohtaa, josta vapautus puuttuu.

## Korjaus

Joko lisätään `delete number;` ennen funktion loppua, tai mieluummin käytetään `std::make_unique`-funktiota kuten `doesNotLeak()` tekee.

## Yleisperiaate

Muisti vuotaa, kun **viimeinen osoitin** keon lohkoon katoaa ennen vapautusta. Pino siivoaa itsensä automaattisesti, mutta keon muistin vapauttaa vain joku, jolla on sen osoite.
