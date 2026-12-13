# ErrorPathLeak1 – virhehaara ohittaa vapautuksen

**Tiedosto:** `C/ErrorPathLeak1.c`

## Mitä esimerkki näyttää

Funktio varaa kolme resurssia peräkkäin: puskurin (`input`), tiedoston (`log`) ja toisen puskurin (`output`). Jokainen vaihe voi epäonnistua, ja silloin kaikki **siihen mennessä** varattu pitää vapauttaa.

- **A (`goto cleanup`):** kaikki virhehaarat hyppäävät yhteen siivousosioon, joka vapauttaa kaiken. Vuotoa ei synny.
- **B (aikaiset `return`it):** jokainen haara siivoaa itse, ja askeleen 3 haara unohtaa `free(input)`-kutsun. Tuloksena on 100 tavun vuoto.

## Miksi B vuotaa

```c
char *output = ...;                // askel 3 epäonnistuu
if (output == NULL) {
    fclose(log);                   // askel 2 vapautetaan...
    return -1;                     // ...mutta askel 1 (input) unohtuu
}
```

Kun siivous kirjoitetaan jokaiseen haaraan erikseen, sama koodi toistuu monessa paikassa, ja yksi haaroista jää helposti puutteelliseksi. Testasin molemmat versiot kaikilla `failAt`-arvoilla 0–3: A ei vuoda koskaan, ja B vuotaa vain, kun askel 3 epäonnistuu. **Virhe on haarassa, jota tavallinen testiajo ei koskaan käy läpi.**

## Miksi `goto cleanup` toimii

```c
char *input = NULL; FILE *log = NULL; char *output = NULL;   // kaikki aluksi "ei varattu"
...
cleanup:                 // AINOA paikka, jossa vapautetaan
    free(output);        // käänteisessä järjestyksessä
    if (log != NULL)
        fclose(log);     // fclose(NULL) ei ole sallittu, free(NULL) on
    free(input);
    return result;
```

- Koska resurssit alustetaan `NULL`-arvolla, siivous tietää, mitä on oikeasti varattu.
- Vapautus on kirjoitettu **kerran**, joten mikään virhehaara ei voi unohtaa mitään.
- **Käänteinen järjestys:** myöhemmin varattu resurssi voi riippua aiemmasta, joten se puretaan ensin. Tässä esimerkissä resurssit eivät riipu toisistaan, mutta tapa pitää koodin oikeana myös silloin, kun riippuvuuksia syntyy myöhemmin.

`goto` on C:ssä hyväksytty juuri tähän käyttöön. Linux-ytimen koodaustyyliohje suosittelee sitä funktioiden keskitettyyn lopetukseen. MISRA C (Motor Industry Software Reliability Association) rajoittaa `goto`-käskyä, mutta sallii eteenpäin tehtävät hypyt.

## Miten epäonnistuminen simuloidaan

```c
char *input = (failAt == 1) ? NULL : malloc(100);
```
Ehdollinen lauseke laskee vain toisen haaran. Kun `failAt` on 1, `malloc`-kutsua ei tehdä lainkaan, ja tulos on `NULL`, aivan kuten oikeassa epäonnistumisessa.

## Mitä ASan näyttää

```
Direct leak of 100 byte(s) ... in processWithEarlyReturns ... ← input:n varausrivi
```
Raportti osoittaa askeleeseen 1, jossa muisti varattiin, mutta virhe on askeleen 3 virhehaarassa. Kysy: **minkä poistumistien kautta tätä ei vapautettu?**

## Huomio: unohtunut `fclose` ei näy vuotona

C-kirjasto pitää jokaisen avoimen `FILE`-rakenteen omassa sisäisessä listassaan, joten unohtunut tiedosto on yhä saavutettavissa. Valgrind näyttää sen vain kohdassa *still reachable* (472 tavua, kun käytetään valintaa `--show-leak-kinds=all`), eikä ASan (AddressSanitizer) näytä sitä lainkaan. Siksi esimerkki unohtaa nimenomaan `free(input)`-kutsun. Avoimet tiedostot, socketit ja lukot pitää tarkistaa lukemalla koodia tai esimerkiksi komennolla `ls /proc/<pid>/fd`.

## Yleisperiaate

Anna funktiolle **yksi poistumistie**, joka vapauttaa kaiken. `goto cleanup` on C:n vastine C++:n RAII:lle (Resource Acquisition Is Initialization, ks. `CPP/ExceptionLeak1`) ja C#:n `using`-lauseelle.
