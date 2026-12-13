# CircularReference1 – `shared_ptr`-sykli

**Tiedosto:** `CPP/CircularReference1.cpp`

## Mitä esimerkki näyttää

Älyosoittimetkin voivat vuotaa. Kun kaksi oliota omistaa toisensa `std::shared_ptr`-osoittimilla, kumpikaan ei vapaudu koskaan. Koodissa ei ole yhtään `new`- tai `delete`-kutsua, ja silti muisti vuotaa.

- **A** (`leakingCycle`): Parent ja Child osoittavat toisiinsa `shared_ptr`-osoittimilla, ja ne vuotavat.
- **B** (`fixedWithWeakPtr`): Child osoittaa Parentiin `weak_ptr`-osoittimella, ja molemmat vapautuvat.

## Miten `shared_ptr` päättää vapautuksesta

Jokaisella oliolla on viitelaskuri (`use_count()`), joka kertoo, montako `shared_ptr`:ää osoittaa siihen. **Olio tuhotaan, kun laskuri putoaa nollaan.** Muuta sääntöä ei ole.

## Miksi A vuotaa

| Rivi | Parentin laskuri | Childin laskuri |
|---|---|---|
| `auto parent = make_shared...` | 1 | – |
| `auto child = make_shared...` | 1 | 1 |
| `parent->child = child;` | 1 | 2 |
| `child->parent = parent;` | **2** | **2** |
| Funktio loppuu, paikalliset muuttujat katoavat | **1** | **1** |

Funktion jälkeen kumpaakin oliota pitää elossa toinen olio. Laskurit eivät koskaan putoa nollaan, koska kumpikaan ei voi tuhoutua ensin. Ohjelma ei myöskään pääse enää kumpaankaan käsiksi.

**Pallovertaus:** olio on ilmapallo ja `shared_ptr` naru. Pallo päästetään irti vasta, kun yksikään naru ei pidä siitä kiinni. A:ssa kaksi palloa pitää toisiaan narusta, joten kumpikaan ei pääse koskaan irti.

## Miksi B ei vuoda

`weak_ptr` osoittaa olioon **kasvattamatta laskuria**. Pallovertauksessa se on katse eikä naru.

1. Parentin laskuri on vain 1, koska ainoa omistaja on paikallinen muuttuja.
2. Kun funktio loppuu, Parentin laskuri putoaa nollaan ja Parent tuhoutuu.
3. Parentin `child`-kenttä vapautuu samalla, joten Childin laskuri putoaa nollaan ja Child tuhoutuu.

Olioon päästään `weak_ptr`:n kautta `lock()`-kutsulla. Se palauttaa väliaikaisen `shared_ptr`:n, tai tyhjän osoittimen, jos olio on jo tuhottu.

## Mitä ASan näyttää

```
Indirect leak of 32 byte(s) in 1 object(s) allocated from:
Indirect leak of 32 byte(s) in 1 object(s) allocated from:
SUMMARY: AddressSanitizer: 64 byte(s) leaked in 2 allocation(s).
```

- **Indirect leak** tarkoittaa, että lohkoon pääsee vain toisen vuotaneen lohkon kautta. Tässä Parent ja Child osoittavat toisiinsa.
- **32 tavua per olio**, koska `make_shared` varaa olion ja viitelaskurin ohjauslohkon samaan muistilohkoon.
- A:n destruktorien tulosteet `destroyed` puuttuvat, mikä näyttää vuodon myös ilman ASania (AddressSanitizer).

## Yleisperiaate

Omistuksen pitää kulkea yhteen suuntaan. Paluusuunnan viittaukset ovat lainaavia, eli ne merkitään `weak_ptr`:llä. Sama sääntö pätee puihin, observereihin ja UI-hierarkioihin. Jos jokainen yhteys omistaa, sykli on väistämätön.

C#:n GC (Garbage Collector) ei vuotaisi tässä tilanteessa, koska se etsii olioita juurista (pino ja static-kentät) eikä laske viittauksia. Viitelaskenta ei tunnista sykliä, joka on irti muusta ohjelmasta.
