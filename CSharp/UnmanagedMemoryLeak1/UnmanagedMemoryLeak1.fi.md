# UnmanagedMemoryLeak1 – natiivimuisti, jota GC ei näe

**Tiedosto:** `CSharp/UnmanagedMemoryLeak1/Program.cs`

## Mitä esimerkki näyttää

GC (Garbage Collector) vapauttaa vain sen muistin, jonka se itse varasi. `NativeBuffer`-olio koostuu kahdesta osasta:

- **pieni C#-olio**, joka on GC:n keossa ja jonka GC näkee
- **10 MB natiivimuistia**, joka on varattu `Marshal.AllocHGlobal`-funktiolla (Linuxissa `malloc`) ja josta GC ei tiedä mitään

Natiivimuistin vapautus on `Dispose()`-metodissa.

- **A:** olio luodaan `using`-lauseella, jolloin `Dispose()` kutsutaan ja muisti vapautuu.
- **B:** `using` puuttuu, joten kukaan ei kutsu `Dispose()`-metodia, ja muisti vuotaa.

**Ero versioiden välillä on yksi sana: `using`.**

## Kuka kutsuu `Dispose()`-metodia

**Aina oma koodisi, ei koskaan GC.** Kutsun voi tehdä joko suoraan (`buffer.Dispose()`) tai `using`-sanalla, jolloin kääntäjä kirjoittaa kutsun:

```csharp
using var buffer = new NativeBuffer(BufferSize);
return new WeakReference(buffer);
```
muuttuu käytännössä tällaiseksi:
```csharp
var buffer = new NativeBuffer(BufferSize);
try     { return new WeakReference(buffer); }
finally { buffer?.Dispose(); }    // finally ajetaan aina: myös returnissa ja poikkeuksessa
```

GC kutsuu ainoastaan **finalisoijaa** (`~NativeBuffer()`), jos luokassa sellainen on, ja silloinkin vasta joskus myöhemmin. Tässä luokassa sitä ei ole, joten B:n muisti vuotaa pysyvästi.

## Tulos

```
A: after:  GC heap 0 MB, process 42 MB
B: C# objects still alive after GC: 0 / 10   ← GC vapautti C#-oliot...
B: after:  GC heap 0 MB, process 132 MB      ← ...mutta natiivimuisti jäi
```

**Tämä on päinvastoin kuin `EventHandlerLeak1`:ssä:**

| | Ovatko C#-oliot elossa? | Mikä mittari kasvaa |
|---|---|---|
| `EventHandlerLeak1` | 10 / 10, koska viittaukset pitävät ne elossa | GC:n keko (ja prosessin muisti) |
| `UnmanagedMemoryLeak1` | 0 / 10, koska GC vapautti ne | **vain** prosessin muisti |

Mittareista voi siis päätellä vuodon tyypin:
- **Molemmat kasvavat:** kyse on loogisesta vuodosta. Etsi viittausketju, joka pitää olioita elossa.
- **Vain prosessin muisti kasvaa:** muisti vuotaa GC:n ulkopuolella. Etsi `IDisposable`-olioita, joita ei vapauteta.

## Miksi luvut eivät ole aivan tasan

Tämä on päättely, jota ei ole varmistettu. Glibc:n `malloc` palauttaa suuret lohkot aluksi suoraan käyttöjärjestelmälle, mutta ensimmäisen vapautuksen jälkeen se nostaa kynnysarvoaan ja alkaa pitää vapautettua muistia itsellään uudelleenkäyttöä varten. Se selittäisi, miksi A:n jälkeen prosessiin jäi noin 12 MB ja miksi B:n kasvu oli 90 MB eikä 100 MB. **"Vapautettu" ei aina tarkoita "palautettu käyttöjärjestelmälle".**

## Esimerkin tekniset yksityiskohdat

- **`IntPtr`** on raaka osoite, jota GC ei seuraa. Se vastaa C:n `void *`-osoitinta.
- **Jokaiselle 4 KB:n sivulle kirjoitetaan**, koska käyttöjärjestelmä antaa sivun prosessin käyttöön vasta ensimmäisellä kirjoituksella. Muuten muisti ei näkyisi `WorkingSet64`-mittauksessa.
- **`_memory = IntPtr.Zero`** `Dispose()`-metodissa estää vapauttamasta samaa muistia kahdesti, jos `Dispose()` kutsutaan uudelleen.

## Korjaus

- Luo `IDisposable`-oliot `using`-lauseella.
- Lisää natiivimuistia omistavaan luokkaan varaverkoksi finalisoija tai käytä `SafeHandle`-luokkaa, joka sisältää tämän valmiina.

## Yleisperiaate

GC vapauttaa *muistia*, mutta ei sulje *resursseja*. Jos luokka toteuttaa `IDisposable`-rajapinnan, se on merkki siitä, että GC ei hoida kaikkea. Sama tilanne syntyy aina, kun C#-koodi käyttää natiivikirjastoa: kuvankäsittely, koodekit, laiteajurit, tietokanta-ajurit ja Unityn `NativeArray`. C#:n `using` vastaa C++:n RAII:ta (Resource Acquisition Is Initialization) ja C:n `goto cleanup` -mallia.
