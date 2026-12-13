# VirtualDestructor1 – kantaluokalta puuttuu virtuaalinen destruktori

**Tiedosto:** `CPP/VirtualDestructor1.cpp`

## Mitä esimerkki näyttää

Aliluokan (`Derived`) olio poistetaan kantaluokan (`Base`) osoittimen kautta. `Derived` omistaa `std::vector`in, jonka puskuri (100 × 4 = 400 tavua) on keossa.

- **A:** `virtual ~Base()`, joten molemmat destruktorit ajetaan, eikä vuotoa synny.
- **B:** `~Base()` ilman `virtual`-sanaa, joten vain `~Base()` ajetaan ja vektorin puskuri vuotaa.

A ajetaan ensin, koska B kaatuu ASanin (AddressSanitizer) alla.

## Mitä `virtual` tarkoittaa

Kun funktiota kutsutaan osoittimen kautta, kutsuttava versio valitaan kahdella mahdollisella tavalla:

| | Ilman `virtual`-sanaa | `virtual`-sanan kanssa |
|---|---|---|
| Milloin valitaan | Käännösaikana | Ajon aikana |
| Mihin valinta perustuu | Osoittimen **tyyppiin** (`Base*`) | Olion **todelliseen tyyppiin** (`Derived`) |

Ajonaikainen valinta tehdään **vtablen** (virtuaalitaulun) kautta. Vtable on luokkakohtainen taulukko funktio-osoittimia, ja jokainen olio tietää, mitä taulua se käyttää.

## Miksi B vuotaa

`delete p` tarkoittaa käytännössä `p->~Base()` ja sen jälkeen muistin vapautusta.

- Koska `~Base()` ei ole virtuaalinen, kääntäjä katsoo vain osoittimen tyyppiä ja kutsuu `~Base()`-destruktoria.
- `~Derived()` jää ajamatta, joten `buffer`-vektorin destruktoria ei kutsuta, eikä sen 400 tavun puskuria vapauteta.

Tulosteessa B:ltä puuttuu rivi `B::Derived destroyed`.

## Mitä ASan näyttää

ASan pysähtyy jo ennen vuotoa virheeseen:
```
ERROR: AddressSanitizer: new-delete-type-mismatch
  size of the allocated type:   24 bytes;
  size of the deallocated type: 1 bytes.
```
Varattu olio oli `Derived` (24 tavua), mutta vapautukselle annettu tyyppi oli `Base` (1 tavu). Itse vuodon saa näkyviin ajamalla:
```
ASAN_OPTIONS=new_delete_type_mismatch=0 ./VirtualDestructor1
```
Silloin raportti näyttää `Direct leak of 400 byte(s)`.

## Muita huomioita

- **`-Wall` ei varoita tästä,** koska `B::Base`-luokassa ei ole yhtään virtuaalifunktiota. `-Wnon-virtual-dtor` varoittaa vain luokista, joissa virtuaalifunktioita on.
- **`override`** aliluokan destruktorissa olisi löytänyt virheen käännösaikana. `~Derived() override` ei käänny, jos kantaluokan destruktori ei ole virtuaalinen.
- **`shared_ptr<Base>`** ei olisi vuotanut, koska se tallentaa todellisen tyypin luontihetkellä. `unique_ptr` ei tee näin.

## Yleisperiaate

Jos luokasta peritään ja olioita poistetaan kantaluokan osoittimen kautta, kantaluokan destruktorin on oltava `virtual`. Jos periytymistä ei ole tarkoitettu, merkitse luokka `final`-sanalla.
