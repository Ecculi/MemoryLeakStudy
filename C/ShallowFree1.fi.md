# ShallowFree1 – rakenne vapautetaan, sen sisältö ei

**Tiedosto:** `C/ShallowFree1.c`

## Mitä esimerkki näyttää

`struct Person` sisältää osoittimia, jotka osoittavat **omiin keon lohkoihinsa**. Pelkkä `free(person)` vapauttaa vain rakenteen, ja sen sisältö vuotaa.

- **A (`deepFree`):** `person_destroy()` vapauttaa ensin sisällön ja sitten rakenteen. Vuotoa ei synny.
- **B (`shallowFree`):** `free(masa)` vapauttaa vain rakenteen, joten nimi ja pisteet vuotavat.

## Muistikuva

`person_create("Masa", 10)` tekee kolme varausta:

```
PINO              KEKO
masa ──────────►  lohko 1: struct Person (24 tavua)
                  ┌───────────────────────┐
                  │ name:   ──────────────┼──► lohko 2: "Masa\0" (5 tavua)
                  │ scores: ──────────────┼──► lohko 3: 10 × int (40 tavua)
                  │ scoreCount: 10        │
                  └───────────────────────┘
```

Rakenteessa on vain **kaksi osoitinta ja yksi luku**: 8 + 8 + 4 tavua ja 4 tavua kohdistuksen täytettä, yhteensä 24 tavua. Nimen merkit ja pisteet ovat aina muualla. `scoreCount` ei ole osoitin, koska siltä puuttuu `*`-merkki, joten luku on suoraan rakenteessa.

## Miksi B vuotaa

`free(masa)` vapauttaa **lohkon 1**. Lohkojen 2 ja 3 osoitteet olivat tallessa vain lohkon 1 sisällä, joten ne katoavat sen mukana. Lohkot 2 ja 3 jäävät kekoon ilman osoitinta.

C:ssä ei ole destruktoreita. `free` ei tiedä mitään rakenteen sisällöstä, vaan se vapauttaa täsmälleen sen yhden lohkon, jonka osoitteen se saa.

## Oikea tapa: luonti- ja tuhoamisfunktio parina

```c
void person_destroy(struct Person *p)
{
    free(p->name);     // 1) sisältö ensin, kun p on vielä voimassa
    free(p->scores);
    free(p);           // 2) rakenne viimeisenä
}
```
**Järjestyksellä on väliä:** jos rakenne vapautettaisiin ensin, `p->name`-kentän lukeminen sen jälkeen olisi use-after-free.

## Mitä ASan ja Valgrind näyttävät

```
Direct leak of 40 byte(s) ... in person_create ... ← scores
Direct leak of 5 byte(s)  ... in person_create ... ← name ("Masa" + '\0')
SUMMARY: AddressSanitizer: 45 byte(s) leaked in 2 allocation(s).
```

- Molemmat vuodot ovat **Direct**-vuotoja, koska niihin osoittanut rakenne on jo vapautettu.
- Rakenne itse ei näy raportissa, koska se vapautettiin oikein.
- Raportti osoittaa `person_create`-funktioon, joka on täysin oikein. Virhe on `shallowFree`-funktiossa. Raportti kertoo **varauspaikan**, ja virheen paikka pitää päätellä vertaamalla: sama luontifunktio vuotaa yhdessä kutsupolussa mutta ei toisessa.

**Jos `free(masa)` puuttuu kokonaan**, Valgrind näyttää 24 tavua *definitely lost* (rakenne) ja 45 tavua *indirectly lost* (sisältö, johon pääsee vain vuotaneen rakenteen kautta). Kun direct-vuoto korjataan, indirect-vuodot katoavat yleensä samalla.

## Yleisperiaate

Jokaisella C:n luontifunktiolla on oma vapautusfunktionsa: `fopen`/`fclose`, `kmalloc`/`kfree`, `person_create`/`person_destroy`. Vapautusfunktio on C:n käsin kirjoitettu destruktori. C++:ssa `std::string` ja `std::vector` vapauttaisivat sisältönsä itse.
