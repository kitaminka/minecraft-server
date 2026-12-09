# Minecraft Server

Game server for Minecraft: Java Edition 1.12.2 version.

## Building and running on Arch Linux

```bash
sudo pacman -S --needed cmake ninja clang openssl
CXX=clang++ cmake -B build -G Ninja
cmake --build build && ./build/minecraft_server
```

 ## Disclaimer

**Not an official Minecraft product. Not approved by or associated with Mojang or Microsoft.**
