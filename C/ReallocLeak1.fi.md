# ReallocLeak1 – `realloc`-sudenkuoppa

**Tiedosto:** `C/ReallocLeak1.c`

## Mitä esimerkki näyttää

`realloc` muuttaa keon lohkon kokoa. Jos se **epäonnistuu**, se palauttaa `NULL`:n, ja **alkuperäinen lohko jää varatuksi**.

- **A (turvallinen):** tulos otetaan ensin väliaikaiseen osoittimeen `tmp`. Jos `realloc` epäonnistuu, `buffer` osoittaa yhä alkuperäiseen lohkoon, joten sen voi vapauttaa.
- **B (vuotaa):** `buffer = realloc(buffer, ...)`. Epäonnistuessaan `realloc` kirjoittaa `NULL`:n ainoan osoittimen päälle.

## Miksi B vuotaa

```c
char *buffer = malloc(16);              // 16 tavua kekoon
buffer = realloc(buffer, HUGE_SIZE);    // realloc epäonnistuu → palauttaa NULL
                                        // buffer = NULL: ainoa osoite 16 tavuun katosi
```

`realloc` itse toimi oikein: se jätti alkuperäisen lohkon ennalleen. Virhe on siinä, että sen tulos sijoitettiin suoraan muuttujaan, joka oli lohkon **ainoa** osoitin. Kun `realloc` epäonnistui, `NULL` korvasi osoitteen, ja 16 tavua jäi kekoon ilman osoitinta.

## Oikea tapa

```c
char *tmp = realloc(buffer, newSize);
if (tmp == NULL) {
    free(buffer);       // buffer on yhä voimassa: vapautetaan tai käytetään edelleen
    return;
}
buffer = tmp;           // vasta onnistuessa otetaan uusi osoite käyttöön
```

Onnistuessaan `realloc` voi siirtää lohkon uuteen osoitteeseen tai kasvattaa sitä paikallaan, joten ohjelman pitää aina jatkaa sillä osoittimella, jonka `realloc` palautti.

## Miten epäonnistuminen pakotetaan esimerkissä

- **`HUGE_SIZE = SIZE_MAX / 2`** on noin 9,2 eksatavua, joten `realloc` epäonnistuu varmasti. `SIZE_MAX` tulee otsakkeesta `<stdint.h>`. Pelkästä `SIZE_MAX`-arvosta GCC varoittaisi jo käännösvaiheessa, koska se ylittää olion suurimman sallitun koon (`PTRDIFF_MAX`).
- **`__asan_default_options`** käskee ASania (AddressSanitizer) palauttamaan `NULL`:n mahdottomasta varauksesta eikä kaatamaan ohjelmaa. Ilman sitä virhepolkua ei päästäisi testaamaan.
- Tulosteessa näkyvä varoitus `WARNING: AddressSanitizer failed to allocate 0x7fffffffffffffff bytes` on odotettu.

## Mitä ASan näyttää

```
Direct leak of 16 byte(s) in 1 object(s) allocated from:
    #1 ... in leakingRealloc ... ← rivi char *buffer = malloc(16);
```

## `setvbuf(stdout, NULL, _IOLBF, 0);`

`printf` kirjoittaa puskuriin, joka tyhjennetään putkeen tai tiedostoon tulostettaessa vasta puskurin täyttyessä. LeakSanitizer lopettaa ohjelman niin, että puskuri jää tyhjentämättä, ja tekstit katoavat. Tämä rivi tyhjentää puskurin jokaisen rivinvaihdon jälkeen.

## Yleisperiaate

Oikeassa ohjelmassa `realloc` epäonnistuu harvoin, ja juuri siksi tämä virhe läpäisee testit. Sama "väliaikainen osoitin ensin" -sääntö pätee jokaiseen funktioon, joka palauttaa joko uuden osoittimen tai `NULL`:n ja jättää vanhan resurssin elämään.
