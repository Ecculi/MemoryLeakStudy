# DanglingPointer1 – vapautetun muistin käyttö (keko)

**Tiedosto:** `CPP/DanglingPointer1.cpp`

## Mitä esimerkki näyttää

Tämä on muistivuodon vastakohta: muisti vapautetaan **liian aikaisin**, ja sitä käytetään vapautuksen jälkeen. Virheen nimi on *use-after-free*, ja vapautettuun muistiin jäänyt osoitin on *dangling pointer* (roikkuva osoitin).

## Mitä tapahtuu vaihe vaiheelta

```cpp
int *p1 = new int[10];   // kekoon 10 int-lukua (40 tavua)
int *p2 = p1;            // p2 osoittaa SAMAAN lohkoon
delete[] p1;             // lohko vapautetaan
```

| Kohta | Tilanne |
|---|---|
| **A** | Lohko on voimassa, ja molemmat osoittimet ovat kunnossa. |
| **B** | Lohko on vapautettu, mutta **molemmissa osoittimissa on yhä vanha osoite**. Mikään osoittimessa ei kerro, että muisti on poissa. |
| **C** | `p1 = nullptr;` korjaa vain `p1`:n. `p2` osoittaa yhä vapautettuun muistiin ja näyttää aivan tavalliselta osoittimelta. |
| **D** | `*p2` lukee vapautettua muistia. Tämä on määrittelemätöntä käytöstä (undefined behavior). |

## Miksi tämä on vaarallista

`delete` vapauttaa **muistin**, mutta ei muuta yhtäkään osoitinta. Kaikki kopiot vanhasta osoitteesta jäävät roikkumaan. `nullptr`-arvon voi tarkistaa, mutta roikkuvaa osoitinta ei voi tunnistaa mitenkään.

Kohdan D tulos riippuu käännöksestä ja kirjastosta:

- **Ilman ASania** tuloste voi olla roskaa, ohjelma voi kaatua tai kaikki voi näyttää toimivan. Testissä tulostui roskaa ja ohjelma päättyi normaalisti, joten virhe jäi kokonaan huomaamatta.
- **ASan** (AddressSanitizer) pysäyttää ohjelman kohtaan D virheellä `heap-use-after-free` ja kertoo, missä lohko varattiin ja missä se vapautettiin.

Kohdat B ja C tulostavat vain osoittimien **arvot**. Arvon tulostaminen on turvallista, mutta sen osoittaman muistin lukeminen ei ole. Siksi vaarallinen luku on viimeisenä kohdassa D.

## Korjaus

- Älä säilytä raakoja kopioita osoittimesta, jonka joku muu voi vapauttaa.
- Käytä älyosoittimia. `std::weak_ptr` tietää, onko olio vielä elossa (`lock()` palauttaa tyhjän, jos ei ole).

## Yleisperiaate

Vuoto tarkoittaa, että muisti vapautetaan liian **myöhään** (ei koskaan). Use-after-free tarkoittaa, että muisti vapautetaan liian **aikaisin**. Kummassakin osoittimen ja muistin elinikä eivät vastaa toisiaan.
