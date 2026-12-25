# Chinese (NTSC) release — zh-cn branch

This branch adds the Chinese (NTSC) Xbox 360 release of Need for Speed: Most Wanted to
SpeedBreaker, and draws the launcher, installer and settings menu in Simplified Chinese
when that release is in use.

## The game release

| | USA (baseline) | Chinese (NTSC) |
|---|---|---|
| `default.xex` size | 3,936,256 bytes | 3,940,352 bytes (same as PAL ES) |
| `default.xex` SHA-256 | `aebdf3c1…4ba4c` | `0cd7b9fa…432e64` |
| Disc language id | 0 (`english`) | 9 (`chinese`) |
| Movies / speech | English (`_ntsc`) | English (`_ntsc`) |
| Saves | `save` | `save-zh-cn` |

The Chinese `default.xex` has the same size as the PAL ES one, so the installer tells them
apart by SHA-256 (`ManifestForXexFile()` in `runtime/install/manifest.cpp`); the size is
only a quick filter. Everything else follows the region pattern of `docs/REGION_PAL_DE.md`:

- `ppc-zh-cn/` — recompiled PowerPC code, in namespace `zh_cn` (222 files, 56,393 functions).
- `config/zh-cn/nfsmw.toml`, `config/zh-cn/switch_tables.toml` — the recompiler inputs.
- `runtime/region/zh_cn_addresses.inc` — 170 USA → Chinese address mappings.
- `runtime/region/zh_cn_names.h` — 78 hook name mappings.
- `runtime/install/manifest_zh_cn.inc` — 45 files, 5,019,504,865 bytes.
- `runtime/region/region.h` — `Release::ZhCn`, `IsZhCn()`, `IsNonUsa()`; `IsPal()` now only
  means the PAL movie suffix.

## The Chinese interface

The interface is only translated on the Chinese release (`region::IsZhCn()`); the other
releases keep the English text they had. `runtime/ui/l10n.h`:

- `l10n::T(text)` — looks `text` (the English string, exactly as it is written in the code)
  up in the table `runtime/ui/l10n_zh_cn.cpp` and returns the Chinese string; on other
  releases, or when a key is missing, it returns `text` unchanged.
- `l10n::S(text)` — the longest match first: for strings the code builds at run time from
  fixed pieces (`"Saved: " + path`).
- `l10n::Chinese()` — whether the interface is being drawn in Chinese.

Settings rows go through `settings::Info(id).label` / `.description` and
`settings::FormatValue()`, all of which end up in `l10n::T()`, so a row added to
`runtime/user/settings.cpp` only needs its label, description and option labels added to
`l10n_zh_cn.cpp`. `runtime/ui/settings_menu.cpp` and `runtime/ui/update_dialog.cpp` wrap the
text they draw in `l10n::T()`; `runtime/game/language.cpp` has `NoteZh()` for the language
note of the Language row, whose names come from the same table.

Adding or changing a translation:

1. Edit `runtime/ui/l10n_zh_cn.cpp`: `{ "English key", "中文译文" }`.
2. Keep `printf` / `std::format` placeholders identical in kind, order and count
   (a digit before `%` is a percentage, not a placeholder).
3. Run `python3 scripts/zh_cn_l10n_check.py`: it checks unique keys, matching
   placeholders, and that every character of every translation is in the embedded font.

### The font

Roboto Medium stays the Latin face; Chinese glyphs fall back to Noto Sans SC Medium
(OFL-1.1), merged into the same ImGui font (`runtime/ui/ui.cpp`) and embedded through
`generated/ui_font_zh_cn.inc`. The subset is kept at ASCII, Latin-1, punctuation, symbols,
arrows and all of GB2312 (6,763 Chinese characters, `scripts/zh_cn_font.py`), so ordinary
text edits never need a new font; the font is only regenerated if the character set must
change (the script's header has the commands). The merge is installed on every release
because the UI is set up before the disc is identified; ImGui 1.92 bakes glyphs on demand,
so other releases load none of them.

## Building it

Follow the README's step 1 for the build tools (Xcode command line tools, CMake, Ninja, Homebrew's
LLVM; `gh` optional). Then, from the repository root, with your own legally owned US and Chinese
discs:

```sh
scripts/setup_tools.sh    # XenonRecomp + SpeedBreaker's patches, extract-xiso, FFmpeg's XMA decoder

# Unpack both discs and check the two executables.
mkdir -p game/files game/files-zh-cn
tools/extract-xiso/build/extract-xiso -d game/files -x /path/to/us-backup.iso
tools/extract-xiso/build/extract-xiso -d game/files-zh-cn -x /path/to/chinese-backup.iso
shasum -a 256 game/files/default.xex        # aebdf3c14d1e4e4ed2c130d94bc1a0e97bd6d5bf39bdfdef33c3909c9cc4ba4c
shasum -a 256 game/files-zh-cn/default.xex  # 0cd7b9fa3957de085e298c91faa726116ad0079abaefead82c2f3337ee432e64

# Recompile both releases into ppc/ and ppc-zh-cn/.
tools/XenonRecomp/build/XenonRecomp/XenonRecomp config/nfsmw.toml tools/XenonRecomp/XenonUtils/ppc_context.h
tools/XenonRecomp/build/XenonRecomp/XenonRecomp config/zh-cn/nfsmw.toml tools/XenonRecomp/XenonUtils/ppc_context.h
python3 scripts/region_ppc.py ppc-zh-cn zh_cn
```

Then the README's step 3. With `scripts/macos/build_deps.sh build/deps` (macOS 15 libraries, as
the upstream release) the app runs on macOS 15 and later. The Homebrew route builds an app for
your own macOS only; on this branch's machine that was:

```sh
cmake -S . -B build/main -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=/opt/homebrew/opt/llvm/bin/clang \
  -DCMAKE_CXX_COMPILER=/opt/homebrew/opt/llvm/bin/clang++ \
  -DCMAKE_PREFIX_PATH=/opt/homebrew -DCMAKE_OSX_DEPLOYMENT_TARGET=27.0
ninja -C build/main SpeedBreaker
SB_UNTAGGED=1 python3 scripts/macos/make_app.py build/main build/app --dmg
```

`SB_ZH_CN` (CMake cache) defaults to `AUTO`: the Chinese code is linked when `ppc-zh-cn/` exists;
`-DSB_ZH_CN=OFF` leaves it out. Without it the installer refuses the Chinese disc (the manifest
says the build lacks its code), and the interface stays English on every other disc.

Checks: `build/main/runtime/SpeedBreaker --verify game/files-zh-cn` prints
`All 45 files match the original disc, Chinese (NTSC)`; `ctest --test-dir build/main` runs the
new tests (`region_manifest_test_zh_cn`, `region_addresses_check_zh_cn`, `language_test`,
`region_parity_check`, plus the menu source checks). `install_folder_test` needs `chmod +a`
(ACLs), which some sandboxes refuse.

## Running it

Put the Chinese game folder where the installer finds it, or name it for one run with
`NFSMW_GAME_DIR=/path/to/nfsmw-chinese` (it must hold `default.xex` of 3,940,352 bytes; the
installer tells it from PAL ES by SHA-256). Its saves go to a `save-zh-cn` folder of their own.
F1 opens the settings menu, in Chinese.
