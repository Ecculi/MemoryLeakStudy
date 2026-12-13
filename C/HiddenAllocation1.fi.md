# HiddenAllocation1 – kirjasto varaa muistin puolestasi

**Tiedosto:** `C/HiddenAllocation1.c`

## Mitä esimerkki näyttää

Omassa koodissa ei ole yhtään `malloc`-kutsua, mutta kaksi kirjastofunktiota varaa muistia sen puolesta. Muisti on silti **kutsujan** vastuulla.

- **`strdup("sensor-B")`** palauttaa `malloc`-funktiolla varatun kopion merkkijonosta.
- **`getline(&line, &size, file)`** varaa rivipuskurin ja kasvattaa sitä tarvittaessa.

A vapauttaa molemmat. B sulkee tiedoston, mutta unohtaa ne, joten 120 + 9 = 129 tavua vuotaa.

## Mitä `strdup` tekee

```c
char *name = strdup("sensor-A");
```
vastaa käytännössä tätä:
```c
size_t len = strlen(s) + 1;   // "sensor-A" = 8 merkkiä + '\0' = 9 tavua
char *copy = malloc(len);     // ← piilotettu malloc
memcpy(copy, s, len);
return copy;                  // kutsuja omistaa nyt tämän muistin
```

| Mitä | Missä | Elinikä |
|---|---|---|
| `"sensor-A"` lähdekoodissa | static-alue (`.rodata`) | koko ohjelman ajan, vain luku |
| `name` (osoitin) | pino | funktion loppuun |
| kopio | keko | kunnes kutsutaan `free(name)` |

Kopioon voi kirjoittaa, mutta merkkijonovakioon ei voi.

## Miten `getline` varaa

```c
char  *line = NULL;   // NULL ja 0: getline varaa puskurin itse
size_t size = 0;
getline(&line, &size, config);
```
`getline` saa **muuttujien osoitteet** (`&line`, `&size`), jotta se voi tallentaa niihin varaamansa puskurin osoitteen ja koon. Tämä on C:n tapa muuttaa kutsujan muuttujaa. Glibc:ssä ensimmäinen puskuri on 120 tavua, mutta koko on toteutuksen yksityiskohta.

## Mitä ASan ja Valgrind näyttävät

Ylimmät kehykset ovat C-kirjastossa eivätkä omassa koodissa:
```
#1 ... in __GI___getdelim libio/iogetdelim.c:65   ← C-kirjaston sisällä
#2 ... in getline
#3 ... in forgetsHiddenAllocations ...:63         ← ensimmäinen oma rivi
```

- Hyppää alaspäin **ensimmäiseen kehykseen omassa tiedostossasi**. Se on kutsu, joka varasi muistin.
- Valgrindin raportissa näkyy `getdelim` eikä `getline`. Glibc:ssä `getline` vain kutsuu `getdelim`-funktiota erotinmerkillä `'\n'`, ja kääntäjä on todennäköisesti optimoinut kutsun hypyksi, jolloin `getline` ei saa omaa kehystä. ASan taas näyttää `getline`-kehyksen, koska se sieppaa kyseisen funktion. Luotettavin kohta on aina ensimmäinen oma rivi.

## Muita huomioita

- `fmemopen` lukee merkkijonoa kuin tiedostoa, joten esimerkki ei tarvitse oikeaa tiedostoa.
- Muita yleisiä muistia varaavia funktioita ovat `realpath(path, NULL)`, `getcwd(NULL, 0)`, `asprintf` ja `scandir`.
- Unohtunut `fclose` ei näkyisi vuotona (ks. `ErrorPathLeak1`).

## Yleisperiaate

C:n funktion nimi ei kerro, varaako funktio muistia: `strcpy` ei varaa, mutta `strdup` varaa. Jos funktio palauttaa osoittimen tai täyttää osoitinparametrin, tarkista dokumentaatiosta, kuka omistaa muistin ja miten se vapautetaan. Esimerkiksi `man 3 strdup` kertoo tämän suoraan.
