# LinkedListFree1 – solmua luetaan vapautuksen jälkeen

**Tiedosto:** `C/LinkedListFree1.c`

## Mitä esimerkki näyttää

Linkitetty lista vapautetaan solmu kerrallaan.

- **A (`list_free_correct`):** seuraavan solmun osoite luetaan talteen ennen `free`-kutsua. Toimii oikein.
- **B (`list_free_broken`):** `for`-silmukka lukee `node->next`-kentän juuri vapautetusta solmusta (use-after-free).

A ajetaan ensin, koska B voi kaataa ohjelman.

## Miksi B on rikki

```c
for (struct Node *node = head; node != NULL; node = node->next)
    free(node);
```

`for`-silmukan osat suoritetaan tässä järjestyksessä:
```
1. alustus → 2. ehto → 3. runko → 4. kolmas osa → 2. ehto → 3. runko → ...
```
Jokaisella kierroksella **runko** (`free(node)`) ajetaan **ennen** kolmatta osaa (`node = node->next`). Silmukka lukee siis `next`-kentän solmusta, joka on juuri vapautettu.

Vapautuksen jälkeen muisti kuuluu taas muistinvaraajalle, joka kirjoittaa vapautettuihin lohkoihin omaa kirjanpitoaan. `next`-kentässä ei siksi ole enää seuraavan solmun osoitetta, vaan varaajan sisäistä dataa.

## Korjaus

```c
while (node != NULL) {
    struct Node *next = node->next;   // 1) lue seuraava, kun solmu on vielä voimassa
    free(node);                       // 2) vasta sitten vapauta
    node = next;                      // 3) jatka tallennetulla osoitteella
}
```

## Sama virhe, eri oireet

| Ajo | Tulos |
|---|---|
| ASan (AddressSanitizer) | `heap-use-after-free`, ja raportti kertoo luku- ja vapautusrivin |
| Release, glibc 2.31 (Codespace) | `free(): double free detected in tcache 2`, ohjelma pysähtyy (`Aborted`) |
| Release, glibc 2.39 | `Segmentation fault` |

ASanin raportti näyttää koko tarinan:
```
READ of size 8 ... in list_free_broken ...:<silmukan rivi>   ← node = node->next
8 bytes inside of 16-byte region                             ← offset 8 = next-kenttä
freed by ... list_free_broken ...:<free-rivi>                ← free(node), askelta aiemmin
```

## Miten vika löydetään pelkästä core dumpista

Tuotannossa käytössä on usein vain lähdekoodi ja core dump. Päättely etenee taaksepäin:

1. Avaa dump GDB:llä (GNU Debugger) ja aja `bt`. Glibc kertoo virheen tyypin (*double free detected*), ja ensimmäinen oman koodin kehys on `list_free_broken`, rivi `free(node)`.
2. **Kysy:** mistä `node` sai arvon, joka osoittaa jo vapautettuun muistiin?
3. `node` saa arvonsa vain kahdesta paikasta: `head`-parametrista (ensimmäisellä kierroksella, jolloin mitään ei ole vielä vapautettu) ja lausekkeesta `node = node->next`.
4. `for`-silmukan suoritusjärjestyksestä seuraa, että `node->next` luetaan `free(node)`-kutsun **jälkeen**.

Core dumpin saa kansioon Codespacessa näin:
```bash
ulimit -c unlimited
sudo sysctl -w kernel.core_pattern=core.%e.%p
gdb ./LinkedListFree1_release core.<...>
(gdb) set pagination off
(gdb) bt
```

## Muita huomioita

- GCC 12 ja uudemmat varoittavat tästä jo käännöksessä (`-Wuse-after-free`). Codespacen GCC 9 ei varoita.
- Release-buildissa paikalliset muuttujat näkyvät GDB:ssä usein tilassa `<optimized out>`.

## Yleisperiaate

`free(p)`-kutsun jälkeen muisti ei ole enää sinun. Lue siitä kaikki tarvittava **ennen** vapautusta. Sama sääntö on `ShallowFree1`:n `person_destroy`-funktiossa.
