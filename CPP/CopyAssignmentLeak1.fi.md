# CopyAssignmentLeak1 – sijoitusoperaattori kirjoittaa osoittimen yli

**Tiedosto:** `CPP/CopyAssignmentLeak1.cpp`

## Mitä esimerkki näyttää

`Message`-luokka omistaa keon puskurin raa'an `char*`-osoittimen kautta. Itse kirjoitettu sijoitusoperaattori (`operator=`) varaa uuden puskurin ja kirjoittaa sen osoitteen vanhan päälle vapauttamatta vanhaa puskuria.

## Mitä tapahtuu vaihe vaiheelta

```cpp
Message greeting("Hello");   // greeting.data → "Hello\0" (6 tavua keossa)
Message target("World");     // target.data   → "World\0" (6 tavua keossa)
target = greeting;           // sama kuin target.operator=(greeting)
```

`operator=`-funktion sisällä `this` osoittaa olioon `target` ja `other` on viittaus olioon `greeting`:

```cpp
length = other.length;             // 5
data = new char[length + 1];       // ← uusi osoite kirjoitetaan target.data-kenttään
std::strcpy(data, other.data);     //   kopioidaan "Hello"
```

Rivi `data = new char[...]` korvaa `target.data`-kentän ainoan osoitteen, joka osoitti "World"-puskuriin. Puskuri jää kekoon, mutta siihen ei osoita enää mikään, joten se vuotaa. Destruktori ei auta, koska se vapauttaa vain sen puskurin, johon `data` osoittaa silloin, eli uuden "Hello"-kopion.

## Mitä ASan näyttää

```
Direct leak of 6 byte(s) in 1 object(s) allocated from:
    #1 ... in Message::Message(char const*) ...
    #2 ... in main ...                       ← rivi Message target("World");
```

- **6 tavua** = "World" (5 merkkiä) + lopetusmerkki `'\0'`.
- Raportti osoittaa **konstruktoriin**, jossa puskuri varattiin, eikä `operator=`-funktioon, jossa virhe on. Varauspaikasta joutuu päättelemään, missä viimeinen osoitin katosi.

## Korjaukset

**A (yksinkertainen):** `delete[] data;` ennen uutta varausta. Tällä tavalla tehty korjaus on heikko: jos `new` heittää poikkeuksen `std::bad_alloc`, `data` jää roikkumaan vapautettuun muistiin. Kun olio myöhemmin tuhoutuu, destruktori vapauttaa saman muistin toisen kerran (double free).

**B (parempi):** varaa ja kopioi ensin, vapauta vanha vasta sitten:
```cpp
char* newData = new char[other.length + 1];   // jos tämä heittää, olio on yhä ehjä
std::strcpy(newData, other.data);
delete[] data;
data = newData;
```
Tällöin operaatio joko onnistuu kokonaan tai ei muuta mitään. Tätä kutsutaan vahvaksi poikkeustakuuksi (strong exception guarantee).

**Paras (Rule of Zero):** käytä `std::string`-tyyppiä `char*`-osoittimen sijaan. Silloin destruktoria, kopiokonstruktoria tai `operator=`-funktiota ei tarvitse kirjoittaa lainkaan.

## Muita huomioita

- **`if (this != &other)`** estää itseensä sijoittamisen (`greeting = greeting`). Ilman sitä korjaus A vapauttaisi puskurin ja kopioisi sitten juuri vapautetusta muistista.
- **`Message(const Message&) = delete;`** poistaa kopiokonstruktorin. Kääntäjän generoima oletusversio kopioisi pelkän osoittimen, jolloin kaksi oliota vapauttaisi saman puskurin.

## Yleisperiaate

Ennen kuin ylikirjoitat viimeisen osoittimen keon lohkoon, vapauta lohko tai anna osoitin jollekulle muulle. Jos luokka hallitsee resurssia raa'alla osoittimella, sen pitää määritellä destruktori, kopiokonstruktori ja sijoitusoperaattori (Rule of Three). Muuten jokin niistä tekee väärin.
