# Windows build notes

A few things that tripped us up building `env:default`/`debug` (Xteink X4/X3,
ESP32-C3) and `env:x4-pro` on Windows (Windows 10, PlatformIO Core 6.1.19).
These may already be well known to regular contributors; noting them here in
case they save another Windows user the same detour.

## Repository path must not contain spaces (default/debug only)

`pio run -e default` fails immediately with:

```
Error: Detected a whitespace character in project paths.
```

if the repository path contains a space (for example under
`C:\Users\<name>\My Projects\CrossInk`). This check only triggers for the
ESP32-C3 environments (`default`/`debug`); the ESP32-S3 environments
(`x4-pro`, `x4-classic`, etc.) build fine from the same path.

A junction/symlink to a space-free path is not enough: later in the build, a
managed component (observed with `espressif__libsodium`) resolves the
junction back to its real target and fails on the real, space-containing
path. What worked for us: copy the whole checked-out repo (submodules
included) to a real, flat, space-free folder, and build from there.

## tool-scons version conflict (default/debug only)

After fixing the path, the build can get very far (hundreds of files) and
then fail only at the link step:

```
ModuleNotFoundError: No module named 'SCons.Tool.FortranCommon'
```

This matches a known upstream issue (pioarduino/platform-espressif32#572):
`platform.json` for this platform pins SCons 4.8.1, while PlatformIO Core
6.1.19 itself pins SCons 4.11.1, and both installs fight over the same
`packages/tool-scons` folder. Workaround, in `platformio.ini` under
`[c3_firmware]`:

```ini
platform_packages =
  platformio/tool-scons@4.41101.0
```

## Silent hang without PYTHONIOENCODING=utf-8

On a non-UTF-8 Windows console (cp1252), `pio run` can hang silently,
sometimes for a long time, with no new log lines and very low CPU usage.
Root cause: a `UnicodeEncodeError` in the Python thread that reads/echoes
build output (triggered by a character in the fonts/languages report) kills
that thread without killing the build, so the output pipe fills up and the
whole process stalls. Fix, set before `pio run`:

```powershell
$env:PYTHONIOENCODING = "utf-8"
$env:PYTHONUTF8 = "1"
```
