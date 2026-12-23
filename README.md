# Jxmps Big Ballers Menu

Native lib mod menu for Big Ballers Basketball VR (Meta Quest).

## Features

**11 Tabs** — Settings, Favorites, Enabled, Movement, Basketball, Exploits, Visuals, Spawning, Overpowered, Soundboard, Players

**30+ Mods** — Fly, Speed Boost, Jump Boost, Shot Boost, Hitbox Expander, Auto Aim (arc + smoothness), Points Per Shot, Hoop Hitbox, Size Changer, TP Ball Gun, Fling Ball Gun, Fling All Balls, Ball ESP, Player Tracers, Ball Tracers, Unlock All, Unlock Dev Items, All Score Effects, Titles, Levels, Orbit Balls On Me, Orbit Gun, Freeze All Balls, Disconnect, TP to Player, Blind Player, Orbit on Player

**UI** — ImGui overlay with DNA helix animation, mouse-style cursor, accent color presets + RGB picker, star favorites, enabled tracking, manual slider type-in

## Build

Requires Android NDK and ImGui (place in `deps/imgui/`).

```bash
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake \
         -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29
make -j$(nproc)
```

## Patch

```bash
python3 patcher.py build/libjxmps_menu.so
```

## Anti-Root Bypass

1. Root with Magisk
2. Enable DenyList for Big Ballers
3. Launch game — menu loads with the patched APK
4. Press **B button** to toggle menu

## JOIN /jxmp FOR MODS
