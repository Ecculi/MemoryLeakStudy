# EventHandlerLeak1 – tapahtuman tilaus pitää olion elossa

**Tiedosto:** `CSharp/EventHandlerLeak1/Program.cs`

## Mitä esimerkki näyttää

C#:ssa ei ole `free`- eikä `delete`-kutsuja. GC (Garbage Collector) vapauttaa olion, kun siihen ei enää pääse mistään. C#:n muistivuoto tarkoittaa siksi lähes aina tätä: **jokin pitkäikäinen viittaa yhä olioon, jota kukaan ei tarvitse.** Tunnetuin esimerkki on tapahtuman (`event`) tilaus.

- **A:** tilaaja purkaa tilauksen (`-=`), ja GC vapauttaa sen.
- **B:** tilausta ei pureta, joten pitkäikäinen julkaisija pitää tilaajaa ja sen 1 MB:n puskuria elossa ikuisesti.

## Miksi B vuotaa

```csharp
publisher.DataReceived += OnData;
```
Tämä rivi tallentaa julkaisijan tapahtumaan viittauksen tilaajaolioon, koska `OnData` on tilaajan metodi. Viittausketju on tällainen:

```
static-kenttä LongLivedPublisher  (GC:n juuri: elää koko ohjelman ajan)
   → Publisher.DataReceived-tapahtuma
      → Subscriber-olio
         → 1 MB:n puskuri
```

GC etsii olioita **juurista** (staattiset kentät, pinon paikalliset muuttujat, aktiiviset ajastimet). Kaikki, mihin juuresta pääsee, pysyy elossa. Koska ketju alkaa staattisesta kentästä, GC ei voi vapauttaa mitään sen varrella. Ohjelma ei enää käytä tilaajaa, mutta GC ei voi tietää sitä.

## Miten vuoto todistetaan

C#:ssa ei voi käyttää ASania (AddressSanitizer) tai Valgrindia, koska muistia hallitsee GC. Vuoto todistetaan koodissa:

1. **`WeakReference`** seuraa oliota pitämättä sitä elossa, kuten C++:n `weak_ptr`.
2. GC:n ajo pakotetaan: `GC.Collect(); GC.WaitForPendingFinalizers(); GC.Collect();`
3. **`IsAlive == true`** tarkoittaa, että jokin viittaa olioon yhä.

## Tulos

```
A: subscribers still alive after GC: 0 / 10     ← tilaus purettu: GC vapautti kaikki
B: subscribers still alive after GC: 10 / 10    ← tapahtuma pitää kaikki elossa
B: heap after:  10 MB                           ← 10 tilaajaa × 1 MB
```

## Miksi `-c Release` ja `[MethodImpl(NoInlining)]`

Debug-buildissa JIT-kääntäjä (Just-In-Time) voi pitää paikallisia muuttujia elossa metodin loppuun asti, jolloin A:kin näyttäisi vuotavan. Tilaaja luodaan siksi omassa metodissaan, jota ei saa upottaa kutsujaan. Kun metodi palaa, sen kehys ja viittaus ovat varmasti poissa.

## Korjaus

Jokaiselle `+=`-tilaukselle pitkäikäisen olion tapahtumaan tarvitaan vastaava `-=`. Tavallisesti tilaus puretaan `Dispose()`-metodissa tai elinkaaren lopetusmetodissa, kuten ikkunan sulkemisessa.

## Yleisperiaate

C#:n vuoto on muisti, johon on **yhä viittaus**, vaikkei sitä tarvita. C:n vuoto on päinvastoin muisti, johon **ei ole enää osoitinta**. Sama vuototyyppi on C++:n `LogicalLeak1`, ja Unityssä tavallisimpia lähteitä ovat staattiset tapahtumat ja `DontDestroyOnLoad`-oliot.
