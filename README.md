# Shōnen

An action-packed GameBoy emulator

## Building and Running

This project uses CMake as a build system and compiles alongside it's dependencies from scratch. The project uses fairly new features in C++20, included the upgraded C pre-processor macro. Be warned.

To make a build on your platform, run:

```shell
mkdir build
cd build
cmake ..
make
```

Currently it's been tested and being developed primarily in Linux. Tested with both clang and GCC on Arch Linux.

There are some known issues on Windows, with both the MSVC and clang compiler.