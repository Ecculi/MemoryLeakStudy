# MemoryLeakStudy
Memory leaks in different contexts for C \ C++ \ C#


## Tips
- **`AddressSanitizer:DEADLYSIGNAL`?** Newer kernels use 32-bit ASLR (Address Space Layout Randomization), which collides with ASan's shadow memory. The devcontainer fixes this automatically on start; to fix it manually, run `sudo sysctl -w vm.mmap_rnd_bits=28`.