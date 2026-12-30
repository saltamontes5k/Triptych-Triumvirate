# Windows clean build — 2026-12-30 (F21)

## Finding

F21 reported that the Visual Studio 2022 requirement was stated but that no clean Windows build
had been run. The requirement was stated in both READMEs, but the existing `Build/` directory
was an incremental, mixed-generator tree: first created 2026-08-21, reconfigured 2026-12-26 with
CMake 4.3.1 from VS 2026 Community, generator `Visual Studio 17 2022`, and the MSVC 14.44
toolset from VS 2022 Build Tools. The December build notes all cite `rebuild_server.bat`
(`cmake --build`, no configure or wipe). The root README's `build_server.bat` also hardcoded a
VS 2026 Community CMake path, so a VS 2022-only machine could not run it.

This record documents a clean build at HEAD and the fixes needed to make the documented
Windows path portable.

## Source snapshot

- Commit: `09b64233650b6a5d1bf5ac6da21b75003aa4d9b9`. The server tree is identical to
  `3921ed0d3`; the only later commits before this run were two quest files and one doc.
- Clean tree: `git archive HEAD Release-NMS-Server` extracted into an empty directory, so only
  tracked files were present. The ignored `vcpkg/`, `perl/`, and `Build/` directories were
  absent before the run.
- Build date: 2026-12-30 (America/New_York).

## Toolchain

- Visual Studio 2022 Build Tools 17.14.37216.2
- CMake 3.31.6-msvc6 (the CMake bundled with VS 2022 Build Tools)
- MSVC 19.44.35226.0 / toolset 14.44.35207 (`v143`)
- Windows SDK 10.0.26100.0, targeting Windows 10.0.19044
- Generator `Visual Studio 17 2022`, platform `x64`
- Dependencies: EQEmu v1.2 vcpkg export (Boost 1.76, OpenSSL 1.1.1, LuaJIT, MariaDB, mbedTLS,
  libsodium, zlib) and portable Strawberry Perl 5.24.4.1

## Commands and result

From `Release-NMS-Server`:

```
cmake -S . -B Build -G "Visual Studio 17 2022" -A x64 -DEQEMU_BUILD_LOGIN=ON
cmake --build Build --config Release
```

- Configure: exit 0, 192.8 s (16:21:57–16:25:10).
- Build: exit 0, 18 min 34 s (16:25:17–16:43:51), default options (`EQEMU_BUILD_TESTS=OFF`).
- 0 compile/link errors. 41 warning lines, all `C4244` from MSVC STL headers (`optional`,
  `xutility`, `utility`) while compiling `zone`. Project defaults largely disable MSVC warnings,
  so this is not a warning-free build.
- 13 executables, 13 PDBs and 15 libraries were written to `Build/bin/Release`.
  Executables: `world`, `zone`, `eqlaunch`, `loginserver`, `queryserv`, `ucs`,
  `shared_memory`, `export_client_files`, `import_client_files`, `housing_capacity`,
  `housing_install`, `housing_profile_upgrade`, `housing_recovery`.
- `tests.exe` is not part of the default build (`EQEMU_BUILD_TESTS` defaults to `OFF`). A clean
  reconfigure with `-DEQEMU_BUILD_TESTS=ON` and `--target tests` built `tests.exe`; running it
  from the clean runtime directory gave **134 tests, 100% correct**, exit 0 (the only diagnostic
  was the expected missing `eqemu_config.json`).

## Clean-build issue found and fixed

The first clean build produced the binaries but not `zlib-ng1.dll`, `perl524.dll`,
`libgcc_s_sjlj-1.dll`, or `libstdc++-6.dll`. `zone.exe` imports all four: zlib-ng and Perl are
linked by import library, but their runtime DLLs live under `Build/libs/zlibng` and
`perl/x64/perl/bin`, outside `Build/bin/Release`. The runtime directory also had no
opcode/patch configs.

`Release-NMS-Server/zone/CMakeLists.txt` now has a `zone` POST_BUILD step that copies next to
`zone.exe`:

- `zlib-ng1.dll` when zlib-ng is built as a shared library;
- `perl524.dll`, `libgcc_s_sjlj-1.dll`, `libstdc++-6.dll` and `libwinpthread-1.dll` when present;
- `utils/patches/*.conf` and `loginserver/login_util/login_opcodes*.conf`.

After rebuilding `zone`, all of those files were present in `Build/bin/Release`. A clean-built
`zone.exe` then started, loaded its DLLs, and reached the configuration loader; it failed only
because `eqemu_config.json` is intentionally not shipped. All non-system DLL imports resolve
from the runtime directory.

## Build scripts and docs updated

- `build_server.bat` and `rebuild_server.bat` no longer contain a hardcoded VS 2026 CMake path.
  They delegate to `Release-NMS-Server/build-windows.bat` (`--build` and `--build-only`,
  respectively) and propagate its exit code.
- `build-windows.bat` now accepts `--build`, `--build-only` and `--no-pause`; reuses the
  generator recorded in an existing `Build/CMakeCache.txt` so a newer Visual Studio install does
  not break an existing checkout; and copies `patch_RoF2.conf` after a build as a fallback.
- Verified the configure-only path under VS 2022 CMake 3.31.6 / generator `Visual Studio 17 2022`:
  exit 0, 307.8 s. Verified `--build-only`: exit 0. Verified argument and failure-code
  propagation for both root scripts.
- Root `build_server.bat` end-to-end in a second clean tree (configure + build): exit 0,
  16:56:29–17:15:56 (19 min 27 s), 13 executables and 21 runtime DLL/config files in
  `Build/bin/Release`, 0 errors and 41 `C4244` warning lines. The helper detected CMake 4.3.1
  from VS 2026 Community but reused the `Visual Studio 17 2022` generator recorded in the
  existing cache; MSBuild was 17.14 / MSVC 14.44. This exercises the delegated script path,
  not a second independent VS 2022 CMake configure.
- Root and server READMEs now state the VS 2022 baseline, give the correct directory for manual
  commands, mention the portable Perl download, and link this record. The server requirement of
  C++17 was corrected to C++20.

## Dependency-fetch caveat

This environment could not make outbound HTTPS connections (`curl` and CMake failed with
Schannel `SEC_E_NO_CREDENTIALS`), so CMake's first-run download and extraction could not be
exercised. The clean tree was seeded with the existing local `vcpkg/` and `perl/` directories:

- `vcpkg/vcpkg-export-x64.zip`: 138,835,812 bytes, SHA256
  `5700bc20847f64c8c1e66b21861911788f37e7defefb061b7e96994df78d325e`.
- GitHub's API confirmed `EQEmu/EQEmu` release `v1.2` still lists `vcpkg-export-x64.zip` at
  138,835,812 bytes; the `github.com/EQEmu/Server/releases/download/v1.2/...` URL redirects there.
- `perl/x64/strawberry-perl-5.24.4.1-64bit-portable.zip`: 131,411,317 bytes.

A first run on a normal network therefore still depends on those release assets. The download
helper has no hash pinning and does not remove partial zips; that remains a follow-up.

## Verdict

At commit `09b642336`, a clean VS 2022 (`v143`) build of the default server tree succeeds:
0 compile/link errors, all 13 default executables produced, 134/134 unit tests pass when the
tests target is enabled, and the runtime DLL/config payload is copied next to `zone.exe`. F21's
"no clean Windows build" gap is closed for this commit.

Not exercised here: the first-run HTTPS dependency download, a VS 2026 clean build, and
non-MSVC builds.

## Remaining gaps outside this pass

- `Release-NMS-Client/build_eqgame_dll.bat` still hardcodes the VS 2026 Community MSBuild path,
  while the client README states VS 2022.
- Deployment docs still under-specify the runtime location for `eqemu_config.json`,
  `login.json`, maps, quests/plugins and housing JSON assets. The build now supplies DLLs and
  opcode/patch configs only.
- `.gitignore` still ignores `Release-NMS-Server/shared_memory/` wholesale even though source
  files there are tracked.
- `.drone.yml` references an untracked `windows-build.ps1`.
