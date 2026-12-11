// EventHandlerLeak1/Program.cs
//
// WHAT THIS SHOWS:
//   C# has a garbage collector (GC): there is no free/delete, and an object is
//   released when nothing can reach it anymore. A "leak" in C# means that something
//   long-lived still holds a reference to an object nobody needs.
//   The classic case: an event subscription.
//     publisher.DataReceived += subscriber.OnData;
//   The publisher's event now holds a reference to the subscriber.
//   A) The subscriber unsubscribes (-=) when it is done -> the GC can collect it.
//   B) The subscriber never unsubscribes -> the long-lived publisher keeps it alive
//      forever, together with everything it owns (here: a 1 MB buffer).
//
// KEY RULE: every += on a longer-lived object's event needs a matching -=
//           (typically in Dispose()).
//
// HOW THE LEAK IS PROVEN WITHOUT ASan/Valgrind:
//   WeakReference points to an object WITHOUT keeping it alive (like C++ weak_ptr).
//   After forcing a full GC, IsAlive == true means something still references the object.
//
// Manual run: on Terminal window:
// cd /workspaces/MemoryLeakStudy/CSharp/EventHandlerLeak1
// dotnet run -c Release

using System.Runtime.CompilerServices;

class Publisher                         // long-lived: e.g. a service, a sensor, a static hub
{
    public event EventHandler? DataReceived;

    public void Raise() => DataReceived?.Invoke(this, EventArgs.Empty);
}

class Subscriber                        // short-lived: e.g. a window, a view, a request handler
{
    private readonly byte[] _buffer = new byte[1024 * 1024];   // 1 MB, so the leak is visible

    public Subscriber(Publisher publisher)
    {
        publisher.DataReceived += OnData;       // the publisher now references this object
    }

    public void Unsubscribe(Publisher publisher)
    {
        publisher.DataReceived -= OnData;       // removes that reference again
    }

    private void OnData(object? sender, EventArgs e) { }
}

static class Program
{
    static readonly Publisher LongLivedPublisher = new();      // static: lives until the program ends

    // NoInlining: the subscriber must be created in its own method, so that no local
    // variable in Main can accidentally keep it alive and spoil the test.
    [MethodImpl(MethodImplOptions.NoInlining)]
    static WeakReference CreateSubscriberAndForgetIt(bool unsubscribe)
    {
        var subscriber = new Subscriber(LongLivedPublisher);
        if (unsubscribe)
            subscriber.Unsubscribe(LongLivedPublisher);
        return new WeakReference(subscriber);                  // observe it, but do not own it
    }   // after this, the program has no variable pointing to the subscriber

    static void ForceFullGC()
    {
        GC.Collect();
        GC.WaitForPendingFinalizers();
        GC.Collect();
    }

    static long HeapMB() => GC.GetTotalMemory(forceFullCollection: true) / (1024 * 1024);

    static void Run(string label, bool unsubscribe)
    {
        Console.WriteLine($"{label}: heap before: {HeapMB()} MB");

        var watched = new List<WeakReference>();
        for (int i = 0; i < 10; i++)
            watched.Add(CreateSubscriberAndForgetIt(unsubscribe));

        ForceFullGC();
        int alive = watched.Count(w => w.IsAlive);
        Console.WriteLine($"{label}: subscribers still alive after GC: {alive} / {watched.Count}");
        Console.WriteLine($"{label}: heap after:  {HeapMB()} MB");
    }

    static void Main()
    {
        Console.WriteLine("--- A ---");
        Run("A", unsubscribe: true);

        Console.WriteLine();
        Console.WriteLine("--- B ---");
        Run("B", unsubscribe: false);
    }
}

/* This will print:
--- A ---
A: heap before: 0 MB
A: subscribers still alive after GC: 0 / 10
A: heap after:  0 MB

--- B ---
B: heap before: 0 MB
B: subscribers still alive after GC: 10 / 10
B: heap after:  10 MB
*/