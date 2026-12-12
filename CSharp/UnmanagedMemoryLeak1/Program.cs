// UnmanagedMemoryLeak1/Program.cs
//
// WHAT THIS SHOWS:
//   The garbage collector (GC) only manages memory it allocated itself (the managed heap).
//   Memory allocated outside of it - native/unmanaged memory - is invisible to the GC.
//   A C# class that owns such memory must release it itself, in Dispose().
//   A) The caller creates the object with 'using' -> the compiler inserts a call to
//      Dispose() at the end of the block -> the native memory is freed.
//   B) The caller forgets to dispose -> the GC collects the small C# object,
//      but the native memory it pointed to is never freed -> a real, C-style LEAK.
//
// Where this happens in real code: wrappers around native libraries (image processing,
// codecs, device drivers, database drivers), Marshal.AllocHGlobal, NativeMemory.Alloc,
// and any class that implements IDisposable.
//
// KEY RULE: if a class implements IDisposable, the code that creates it must dispose it,
//           preferably with 'using'. The GC NEVER calls Dispose(): only your code does,
//           either directly (buffer.Dispose()) or through the 'using' keyword.
//
// HOW THE LEAK IS SEEN:
//   GC heap  (GC.GetTotalMemory)        -> only managed memory: stays small in BOTH versions
//   process  (Process.WorkingSet64)     -> all memory the process really uses: grows in B
//
// Manual run: on Terminal window:
// cd /workspaces/MemoryLeakStudy/CSharp/UnmanagedMemoryLeak1
// dotnet run -c Release

using System.Diagnostics;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

sealed class NativeBuffer : IDisposable
{
    private IntPtr _memory;                     // address of native memory: the GC does not follow this

    public NativeBuffer(int size)
    {
        _memory = Marshal.AllocHGlobal(size);   // native allocation (malloc on Linux), outside the GC heap

        // Touch every 4 KB page, so the operating system really gives the memory to the process
        // (untouched pages are only reserved and would not show in the process memory use).
        for (int offset = 0; offset < size; offset += 4096)
            Marshal.WriteByte(_memory, offset, 1);
    }

    public void Dispose()
    {
        if (_memory != IntPtr.Zero)
        {
            Marshal.FreeHGlobal(_memory);       // the C# equivalent of free()
            _memory = IntPtr.Zero;              // makes a second Dispose() harmless
        }
    }
}

static class Program
{
    const int BufferSize = 10 * 1024 * 1024;    // 10 MB of native memory per object
    const int Count = 10;

    [MethodImpl(MethodImplOptions.NoInlining)]
    static WeakReference UseBuffer(bool dispose)
    {
        if (dispose)
        {
            // 'using' makes the compiler call buffer.Dispose() automatically when this block ends,
            // also after 'return' or an exception. It compiles to roughly:
            //     var buffer = new NativeBuffer(BufferSize);
            //     try     { return new WeakReference(buffer); }
            //     finally { buffer?.Dispose(); }
            using var buffer = new NativeBuffer(BufferSize);
            return new WeakReference(buffer);
        }
        else
        {
            var buffer = new NativeBuffer(BufferSize);         // no 'using' -> nobody calls Dispose()
            return new WeakReference(buffer);
        }
    }

    static void ForceFullGC()
    {
        GC.Collect();
        GC.WaitForPendingFinalizers();
        GC.Collect();
    }

    static long GcHeapMB() => GC.GetTotalMemory(forceFullCollection: true) / (1024 * 1024);

    static long ProcessMB()
    {
        using var process = Process.GetCurrentProcess();
        return process.WorkingSet64 / (1024 * 1024);
    }

    static void Run(string label, bool dispose)
    {
        Console.WriteLine($"{label}: before: GC heap {GcHeapMB()} MB, process {ProcessMB()} MB");

        var watched = new List<WeakReference>();
        for (int i = 0; i < Count; i++)
            watched.Add(UseBuffer(dispose));

        ForceFullGC();
        int alive = watched.Count(w => w.IsAlive);
        Console.WriteLine($"{label}: C# objects still alive after GC: {alive} / {Count}");
        Console.WriteLine($"{label}: after:  GC heap {GcHeapMB()} MB, process {ProcessMB()} MB");
    }

    static void Main()
    {
        Console.WriteLine("--- A ---");
        Run("A", dispose: true);

        Console.WriteLine();
        Console.WriteLine("--- B ---");
        Run("B", dispose: false);
    }
}


// This code will print (addresses and PIDs will vary):
/*
--- A ---
A: before: GC heap 0 MB, process 30 MB
A: C# objects still alive after GC: 0 / 10
A: after:  GC heap 0 MB, process 42 MB

--- B ---
B: before: GC heap 0 MB, process 42 MB
B: C# objects still alive after GC: 0 / 10
B: after:  GC heap 0 MB, process 132 MB
*/