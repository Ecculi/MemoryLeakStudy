# MemoryLeakStudy
Memory leaks in different contexts for C \ C++ \ C#

## Quick start: run the examples in 5 steps

### Step 1 – Sign in to GitHub
You need a free GitHub account. Create one at https://github.com/signup if you don't have one yet, then sign in.

### Step 2 – Create your own Codespace
1. Open this repository on GitHub.
2. Click the green **<> Code** button.
3. Select the **Codespaces** tab.
4. Click **Create codespace on main**.

A new browser tab opens with VS Code. The ▷ button and the required settings are installed automatically.

> [!NOTE]
> The first start can take several minutes, because the container is built from scratch. Later starts are much faster.

### Step 3 – Open an example
In the **Explorer** on the left (`Ctrl+Shift+E`), open a folder and click a source file, for example `CPP/HeapMemoryLeak1.cpp`.

### Step 4 – Click ▷
Click **▷ (Run Code)** in the top-right corner of the editor (shortcut `Ctrl+Alt+N`). The button always runs the file currently open in the editor.

The output appears in the **Terminal** panel at the bottom. If the panel is hidden, press `F1`, type **View: Toggle Terminal** and press Enter.

### Step 5 – Stop your Codespace when you're done
Go to https://github.com/codespaces, click **⋯** next to your Codespace and choose **Stop codespace**. If you won't use it again, choose **Delete**.

## Tips
- **`AddressSanitizer:DEADLYSIGNAL`?** Newer kernels use 32-bit ASLR (Address Space Layout Randomization), which collides with AddressSanitizer's (ASan) shadow memory. The devcontainer fixes this automatically on start; to fix it manually, run `sudo sysctl -w vm.mmap_rnd_bits=28`.


## Debug vs. release builds

### ▷ button = debug build with sanitizers (default)
The ▷ button compiles every example with:

```
-Wall -Wextra -g -fsanitize=address,undefined
```

AddressSanitizer (ASan) and UndefinedBehaviorSanitizer (UBSan) show **the cause** of a bug: the exact line where memory was allocated, freed or misused. This is the build to use for learning and for finding bugs.

Sanitizers are **not used in release builds**. They slow the program down roughly 2x, use several times more memory, and are debugging tools, not security protection.

### Release build + Valgrind = what users actually run
To see how a bug behaves in a real release build, compile **without** sanitizers and check the binary with Valgrind:

```bash
# install Valgrind once per Codespace
sudo apt-get update && sudo apt-get install -y valgrind

# C++ example
cd CPP
g++ -O2 -g HeapMemoryLeak1.cpp -o HeapMemoryLeak1_release
./HeapMemoryLeak1_release                                    # runs "fine": the bug is invisible
valgrind --leak-check=full ./HeapMemoryLeak1_release         # Valgrind finds it in the release binary

# C example
cd C
gcc -O2 -g ReallocLeak1.c -o ReallocLeak1_release
valgrind --leak-check=full ./ReallocLeak1_release
```

Notes:
- Keep `-g` in the release build so Valgrind can show line numbers.
- **Don't combine ASan and Valgrind.** Valgrind cannot run a binary built with `-fsanitize=address`.
- `-O2` may change what you see. The compiler can remove an allocation that is never used, so a leak visible in the debug build may disappear in the release build. Run it to find out; don't assume.

## C# examples

C# has a garbage collector (GC), so ASan and Valgrind are not used. A C# "leak" is
memory that is still referenced (logical leak), or memory outside the GC that is
never released (missing `Dispose()`). Each example measures this itself and prints the result.

### Running
Each example is its own project folder (`.csproj` + `Program.cs`).
Open `Program.cs` and click ▷, or run it in the terminal:

```bash
cd CSharp/EventHandlerLeak1
dotnet run -c Release
```

Always use `-c Release` (the ▷ button does). In a Debug build the JIT may keep local
variables alive until the end of a method, and then even the correct version looks like it leaks.

