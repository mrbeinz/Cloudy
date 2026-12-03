# Cloudy

By **mrbeinz** — Roblox external overlay — read-only, out-of-process, DX11.

**Build:** every push to `main` builds `cloudy.exe` on GitHub Actions (Windows runner, MSVC 2022 x64, vcpkg). Download the latest from the Actions tab → latest green run → Artifacts.

## Local build

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
```

Output: `build/Release/cloudy.exe`

## Hotkeys

- `INSERT` — toggle menu + input passthrough
- `END` — clean exit

## Build target

- Roblox client version: `version-a6be0dc9d0dd480e` (merged offsets, dumped 2026-12-01)
- Windows 10/11 x64
- Read-only external — no injection, no writes, separate process
