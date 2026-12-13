# LogicalLeak1 – looginen vuoto: muisti on saavutettavissa, mutta tarpeetonta

**Tiedosto:** `CPP/LogicalLeak1.cpp`

## Mitä esimerkki näyttää

Palvelin lataa kuvia välimuistiin (cache). Jokainen pyyntö on uusi kuva, ja jokainen kuva vie 1 MB.

- **A:** välimuistin koko on rajattu 10 kuvaan, ja vanhin poistetaan. Muistinkäyttö pysyy tasaisena.
- **B:** välimuistista ei poisteta koskaan mitään. Muistinkäyttö kasvaa jokaisella pyynnöllä.

**ASan (AddressSanitizer) ei raportoi B:stä mitään**, ja ohjelma päättyy exit code 0:lla. Tämä on esimerkin tärkein opetus.

## Miksi B on vuoto

Välimuisti on **globaali** muuttuja. Se on static-alueella ja elää koko ohjelman ajan. Kaikki, mitä siihen laitetaan, pysyy elossa niin kauan kuin välimuisti pitää siitä kiinni. B:ssä välimuisti ei päästä koskaan irti.

A:n ja B:n ainoa ero on kaksi riviä:
```cpp
if (cache.size() >= MAX_ENTRIES)
    cache.erase(cache.begin());   // map on järjestyksessä: begin() = pienin id = vanhin
```

## Miksi ASan ei huomaa sitä

1. **Ohjelman ajon aikana** jokainen kuva on saavutettavissa välimuistin kautta. LeakSanitizer raportoi vain muistin, johon mikään ei enää osoita.
2. **Ohjelman lopussa** globaali välimuisti tuhotaan vasta `main`-funktion jälkeen, ja sen destruktori vapauttaa kaikki kuvat. Kun vuototarkistus tehdään, mitään ei ole vuotanut.

Oikea palvelin ei kuitenkaan pääse loppuun asti. Se pyörii viikkoja, ja muistinkäyttö kasvaa, kunnes muisti loppuu.

## Miksi välimuisti käyttää `shared_ptr`:ää

Kutsuja ja välimuisti voivat omistaa saman kuvan yhtä aikaa. Jos A poistaa kuvan välimuistista, kun kutsuja vielä käyttää sitä, kuva pysyy elossa kutsujan `shared_ptr`:n ansiosta. Raa'alla osoittimella kutsujalle jäisi roikkuva osoitin.

## Miten looginen vuoto löydetään

Vuototyökalut eivät auta. Tarvitaan **muistinkäytön seurantaa ajan mittaan**, esimerkiksi prosessin muistin mittausta tai heap profiler -työkalua. Jos muistinkäyttö kasvaa tasaisesti eikä tasaannu, kyseessä on todennäköisesti looginen vuoto.

## Muita huomioita

- "memory: ~X MB" lasketaan esimerkissä kuvien määrästä, eikä sitä mitata prosessista.
- `vector<char>(1024 * 1024)` on 1 MiB (1 048 576 tavua), koska `char` on aina 1 tavu.

## Yleisperiaate

Jokaisella pitkäikäisellä säilöllä (globaali, `static`, singleton) pitää olla poistosääntö: kokoraja, aikaraja tai erillinen siivous. Työkalut löytävät muistin, jota **ei voi enää saavuttaa**. Muisti, jota **ei enää tarvita**, on ohjelmoijan itse löydettävä. Sama vuototyyppi on C#:ssa yleisin (ks. `CSharp/EventHandlerLeak1`).
