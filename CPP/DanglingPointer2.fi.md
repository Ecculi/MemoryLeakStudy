# DanglingPointer2 – osoitin muuttujaan, jonka scope on päättynyt (pino)

**Tiedosto:** `CPP/DanglingPointer2.cpp`

## Mitä esimerkki näyttää

Sama virhe kuin `DanglingPointer1`:ssä, mutta muisti on **pinossa** eikä keossa. Osoitin jää osoittamaan muuttujaan, jonka elinikä on jo päättynyt.

## Mitä tapahtuu vaihe vaiheelta

```cpp
int* p = nullptr;
{
    int x = 42;   // x elää vain tämän {}-lohkon sisällä
    p = &x;       // p osoittaa x:ään
}                 // x:n elinikä päättyy tässä
*p;               // luetaan muuttujaa, jota ei enää ole
```

1. `x` on paikallinen muuttuja, joka elää vain aaltosulkeiden sisällä.
2. `p = &x` tallentaa `x`:n osoitteen. Osoitin on lohkon ulkopuolella, joten se elää pidempään kuin `x`.
3. Kun lohko päättyy, `x` lakkaa olemasta. Sen pinomuisti on vapaata käytettäväksi uudelleen.
4. `*p` lukee muistia, joka ei enää kuulu millekään muuttujalle. Tämä on määrittelemätöntä käytöstä.

## Miksi tulos voi näyttää oikealta

Muistipaikka ei tyhjene, kun `x` lakkaa olemasta. Siinä on yleensä yhä luku 42, kunnes jokin muu koodi käyttää samaa pinoaluetta. Siksi ohjelma voi tulostaa oikean arvon, vaikka se on virheellinen. Tällainen virhe on vaarallinen juuri siksi, että se toimii testeissä ja hajoaa myöhemmin.

## Mitä ASan näyttää

ASan (AddressSanitizer) tunnistaa tämän virheellä `stack-use-after-scope`. Tarkistus on GCC:llä ja Clangilla oletuksena päällä `-fsanitize=address`-lipulla.

## Korjaus

Osoitinta saa käyttää vain niin kauan kuin muuttuja, johon se osoittaa, on olemassa. Jos arvoa tarvitaan lohkon jälkeen, muuttuja määritellään lohkon ulkopuolella tai arvo kopioidaan.

## Yleisperiaate

Osoitin ei pidä muuttujaa hengissä. Pinomuuttujan elinikä päättyy sen lohkon lopussa riippumatta siitä, onko siihen yhä osoittimia. Sama virhe funktiotasolla on C-puolen `ReturnLocalPointer1`.
