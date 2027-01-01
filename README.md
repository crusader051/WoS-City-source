# WoS City

Source code of **WoS City Classic 1.1**, a remaster mod for the PC version of *Spider-Man: Web of Shadows*.
[По-русски ниже](#по-русски)

New lighting, weather and time of day, night lamps, comic outlines, new menus and HUD, a reflex dodge, a charged jump, DualSense support. The mod hooks Direct3D 9 of the game and runs it through DXVK.

This repository is code only. The ready mod is on Nexus Mods as `WoS-City-1.1.zip`.

## What is here

| Folder | What it becomes | Language |
| --- | --- | --- |
| `src/` | `image/pc/wos9.dll`, the mod itself | C++20, HLSL inside |
| `webmenu/` | `menu/webmenu.dll` (and its copy `menu/title/webtitle.dll`) and the menu pages | C++, HTML, JavaScript |
| `launcher/` | `Web of Shadows.exe`, the launcher that also installs and removes the mod | C#, WPF |
| `tools/` | scripts that prepare the build and check the result | Python 3 |

`src/play.cpp` is the main file; each header begins with a few words about what it does.

The fourth binary of the archive, `image/pc/dxvk9.dll`, is not ours. It is the unchanged `x32/d3d9.dll` of [DXVK 3.2.1](https://github.com/doitsujin/dxvk/releases/tag/v3.2.1), SHA-256 `a55b3977be2d0772acdecab9c8dd77737ca796482cc9153ebd98e4a915bcfa99`.

## Build

You need Windows 10 or 11, Python 3 and [llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases) 20261215 (ucrt, x86_64). The C# compiler for the launcher is part of Windows.

```powershell
python tools\get_parts.py WoS-City-1.1.zip
.\build.ps1 -Compiler C:\llvm-mingw-20261215-ucrt-x86_64
python tools\check.py out\wos9.dll WoS-City-1.1.zip
```

1. `get_parts.py` takes the pictures and shader tables out of the released archive. They are built into the binaries but are not kept here, because they come from the game and from comic art. The script checks every piece by SHA-256.
2. `build.ps1` puts the three binaries into `out\`.
3. `check.py` compares your `wos9.dll` with the released one. With this compiler they are the same except for the time of the build that the linker writes into the file.

## What the binaries do

- **wos9.dll** is loaded by the game in place of `d3d9.dll`. It loads `dxvk9.dll`, draws the new picture and interface, reads the pad and changes the game's memory in its own process. Its log is `image\pc\modern.log`.
- **webmenu.dll** shows the local menu pages through Microsoft Edge WebView2, which is part of Windows.
- **Web of Shadows.exe** starts the game and keeps its settings. At the first start it applies `launcher/exe.patch` to the player's own game exe (version 1.1 only, checked by SHA-1), replaces one city file and keeps the originals beside them as `*.original`. `--remove` puts everything back. The game's exe is never shipped.

## What is not here

- Files of the game and pictures or sounds made from them. The `.bin` files, menu pictures and videos are only in the released archive.
- The scripts that made those data files.

## Credits

- [DXVK](https://github.com/doitsujin/dxvk) by Philip Rebohle, Joshua Ashton and others, zlib licence (`third_party/DXVK-LICENSE.txt`)
- [Dear ImGui](https://github.com/ocornut/imgui) 1.91.9b by Omar Cornut, MIT licence (`src/imgui-1.91.9b/LICENSE.txt`)
- Some moves and sounds of the mod come from Spider-Man 3 (PC and PSP)
- The game and its content belong to Activision, Treyarch, Shaba and Marvel. This is a free fan mod, not connected with any of them.

---

## По-русски

Исходный код мода **WoS City Classic 1.1** для PC-версии *Spider-Man: Web of Shadows*. Здесь только код, готовый мод лежит на Nexus Mods (`WoS-City-1.1.zip`).

- `src/` становится `wos9.dll` (сам мод), `webmenu/` становится `webmenu.dll` и страницами меню, `launcher/` становится `Web of Shadows.exe`.
- `dxvk9.dll` не наш: это неизменённый файл из DXVK 3.2.1.
- Сборка: три команды из раздела Build. Первая достаёт из архива мода картинки и таблицы шейдеров, которых в репозитории нет, вторая собирает, третья сравнивает результат с выпущенной DLL.
- Файлов игры здесь нет. Права на игру принадлежат Activision и Marvel, это бесплатный фанатский мод.


## W1.1 source and update-enabled launcher

This source snapshot includes the Classic RC2 HesBack camera fix, the published Electron fallback (the original WebView2 path is unchanged), and the new standalone update-enabled WPF launcher. The native UI experiment and unpublished Electron window-order candidate are not included.

Published mod: https://github.com/crusader051/WoS-City-source/releases/tag/W1.1

The updater checks this repository’s published release assets, verifies the ZIP SHA-256 supplied by GitHub, stages the mod-owned files, and rolls back on an installation error. It keeps the running launcher and existing movement settings instead of overwriting them with an older launcher from the ZIP. The first run asks the user to locate Spider-Man Web of Shadows.exe if the launcher is not already in the game directory; subsequent runs remember that choice. No administrator rights are requested automatically. Install the game in a writable directory such as C:\\Games\\Web of Shadows.

Build with tools/get_parts.py WoS-City-1.1.zip and build.ps1 as described above. The updater source is launcher/UpdateEngine.cs. Game executable, extracted proprietary art, browser executables, generated binaries, and local settings are not included. The separate updater-enabled launcher is newer than the original launcher embedded in the W1.1 release ZIP.
