# ExceptionLeak1 – poikkeus ohittaa `delete`-kutsun

**Tiedosto:** `CPP/ExceptionLeak1.cpp`

## Mitä esimerkki näyttää

Koodissa **on** `delete`-kutsu, mutta poikkeus ohittaa sen. Tämä on todellisessa koodissa yksi yleisimmistä vuodoista, koska koodi näyttää katselmoinnissa oikealta.

- **A** (`processWithRawPointer`): raaka `new[]`, ja `delete[]` on rivillä, jolle ei koskaan päästä. Muisti vuotaa.
- **B** (`processWithUniquePtr`): `std::make_unique<int[]>`, eikä vuotoa synny.

## Miksi A vuotaa

```cpp
int *data = new int[100];     // 1) 400 tavua kekoon
if (fail) throw ...;          // 2) poikkeus: funktiosta poistutaan HETI
delete[] data;                // 3) tätä riviä ei koskaan ajeta
```

Kun poikkeus heitetään, C++ purkaa pinon (*stack unwinding*): funktioista poistutaan yksi kerrallaan, kunnes löytyy sopiva `catch`. Matkalla ajetaan kaikkien paikallisten **olioiden destruktorit**.

`data` on kuitenkin raaka osoitin, pelkkä luku ilman destruktoria. Pinon purku hävittää osoittimen, mutta keon 400 tavua jäävät vapauttamatta.

## Miksi B ei vuoda

`std::unique_ptr` on olio, jolla on destruktori. Kun poikkeus purkaa pinon, `unique_ptr`:n destruktori ajetaan samalla tavalla kuin normaalissa paluussa, ja se vapauttaa muistin. Koodissa ei ole yhtään `delete`-kutsua, eikä sellaista tarvita.

## Mitä ASan näyttää

```
Direct leak of 400 byte(s) in 1 object(s) allocated from:
    #1 ... in processWithRawPointer(bool) ...
```

400 tavua = 100 × `sizeof(int)` = 100 × 4.

## Muita huomioita

- **`catch (const std::exception& e)`:** poikkeus otetaan kiinni viittauksella. Se välttää kopioinnin ja viipaloitumisen (slicing): arvolla kiinni otettuna aliluokan tiedot katoaisivat.
- **Sama koskee aikaista `return`-lausetta.** Mikä tahansa ylimääräinen poistumistie ohittaa käsin kirjoitetun `delete`-kutsun.

## Korjaus

Älä vapauta käsin. Sido vapautus olion destruktoriin käyttämällä `unique_ptr`:ää, `vector`ia tai muuta RAII-tyyppiä (Resource Acquisition Is Initialization).

## Yleisperiaate

Jos vapautus on oma rivinsä, se voidaan ohittaa. Jos vapautus on sidottu scopeen, sitä ei voi ohittaa. C:ssä vastaava ongelma ratkaistaan `goto cleanup` -mallilla (ks. `C/ErrorPathLeak1.c`) ja C#:ssa `using`-lauseella.
