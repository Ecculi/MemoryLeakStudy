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