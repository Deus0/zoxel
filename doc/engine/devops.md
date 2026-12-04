# Devops

## Get a build
- daily builds: github and codeberg releases, "zoxel-nightly" (tag nightly), the newest only (versioned releases
  later); vulkan is the flagship, opengl the fallback:
	- vulkan: windows x64, linux x64 and linux arm zips, android arm apks (phone and xr)
	- opengl: windows x64, linux x64 and linux arm zips, android arm apks (phone and xr)
- any commit or branch: github actions, its build run, artifacts (kept 14 days)

## Build locally

| target | command | output |
|---|---|---|
| linux x64, vulkan, dev | bash bsh/build.sh (vulkan and dev are build.sh's defaults, --release for an optimised one) | bin/zoxel_linux_x64_vulkan_sdl_dev/ ([plans/vulkan.md](../plans/vulkan.md)) |
| linux x64 / arm, vulkan | bash bsh/docker.sh --release --x64 --vulkan (CI: build.sh --release --package --docker --vulkan) | zip/zoxel_linux_x64_vulkan_sdl_<date>.zip (shaderc in it) |
| android arm, vulkan | bash bsh/android/build.sh zoxel --release --signed --vulkan | zip/zoxel_android_arm_vulkan_<date>.apk |
| android xr, vulkan | bash bsh/android/build.sh zoxel --release --signed --xr --vulkan (OpenXR's XR_KHR_vulkan_enable2) | zip/zoxel_android_arm_xr_vulkan_<date>.apk |
| windows x64, vulkan | bash bsh/windows.sh --release --vulkan | zip/zoxel_windows_x64_vulkan_sdl_<date>.zip |
| windows x64, opengl | bash bsh/windows.sh --release --opengl | zip/zoxel_windows_x64_opengl_sdl_<date>.zip |
| linux x64, opengl, dev | bash bsh/build.sh --opengl | bin/zoxel_linux_x64_opengl_sdl_dev/ |
| linux x64, opengl | bash bsh/docker.sh --release --x64 --opengl | zip/zoxel_linux_x64_opengl_sdl_<date>.zip |
| android arm, opengl es | bash bsh/android/prepare.sh, then bash bsh/android/build.sh zoxel --release --signed | zip/zoxel_android_arm_<date>.apk |
| android arm, unsigned | bash bsh/android/build.sh zoxel --release --unsigned | zip/zoxel_android_arm_unsigned_<date>.apk |
| web (webgl 2, emscripten) | bash bsh/web.sh zoxel --release (--logs: logs to the page's console, --package: a zip) | bin/zoxel_web/ (index.html), zip/zoxel_web_<date>.zip |
| all platforms + itch.io | bash bsh/release.sh | zip/, vulkan then opengl, then bsh/itch.sh pushes every channel |

- a clean checkout fetches what it needs, ext/ lib/ inc/ zip/ are gitignored
	- flecs: bash bsh/flecs.sh, downloads 4.2.0 to inc/flecs and applies our [patches](flecs_patches.md)
	- SDL: build.sh downloads (bsh/libs-download.sh) and compiles it (bsh/libs-compile.sh, cmake) into lib/<os>_<arc>
	- windows vulkan: libs-download.sh --vulkan-windows gets msys2's vulkan headers, loader and shaderc packages into
	  ext/vulkan_windows (needs zstd), shaderc's dll goes in the zip, vulkan-1.dll is windows' own
- linux and windows use SDL3, windows cross compiled with mingw
- web: web.sh fetches emscripten's sdk into web/ (gitignored) the first time, sdl3 is emscripten's port
	- python: emsdk and emcc need it; on windows web.sh finds a real one or installs it with winget (user scope,
	  bsh/deps_windows.sh install_windows_python), only for web builds
	- play it: serve bin/zoxel_web (python -m http.server 8080 in it), open http://127.0.0.1:8080
	- tests in a headless browser: bash bsh/web_tst.sh (a default set, pure logic up to a player respawning) or
	  bash bsh/web_tst.sh <names>; builds web.sh --tests (bin/zoxel_web_tst), playwright's chromium in web/, logs in
	  tst/web_<name>.log. CI runs the default set in the web job. zox_web_tst_cpu=<n> slows its cpu n times, as ci's
	  (doc/engine/tests.md)
	- one thread (no -pthread), saves in the browser's IndexedDB (src/_/platforms/web/pre.js), the canvas fills the
	  page (SDL_WINDOW_FILL_DOCUMENT), a click locks the mouse again after alt tab
- docker.sh builds in ubuntu 24.04, older system libs so the build runs on more distros
- bsh/deps.sh lists the apt packages, docker.sh and CI both use it, add new packages there

## Itch.io
- bash bsh/itch.sh (pick), bash bsh/itch.sh zoxel <channel>, bash bsh/itch.sh zoxel all (every channel), bash bsh/itch.sh
  zoxel list (each channel's package, pushes nothing); itch_dry=1 prints the pushes, itch_packages=<dir> (default zip)
- a channel is named from the package's words: <platform>_<arch>, then _xr, then _opengl (vulkan, the flagship, has the
  plain name), html for web, _headless, _arch for a pacman package; dev builds and unsigned apks are never pushed
	- windows_x64 / windows_x64_opengl, linux_x64 / linux_x64_opengl, linux_arm / linux_arm_opengl,
	  android_arm / android_arm_opengl, android_arm_xr / android_arm_xr_opengl, html
- the newest date in a channel's names wins, and is its itch version (2026.11.29); --if-changed skips an upload that
  changed nothing. Android and desktop packages push as files; html's zip is unpacked to a temporary directory and its
  contents push with index.html at the root (Butler's differential scan can't walk the zip as a directory). The
  temporary directory is removed after the push or on exit
- the key: BUTLER_API_KEY, else ~/.config/butler/env, else it asks (in a terminal only, CI fails instead)
- butler is downloaded to ~/.butler/bin the first time, for linux, windows (git bash) or mac

### The itch API key

butler uploads with an API key from your itch account. Make one key for each place that uploads (your pc, GitHub,
later Codeberg), so a leaked one can be revoked without the others.

1. Make a key: log in to itch.io, then your avatar (top right), Settings, API keys
   (https://itch.io/user/settings/api-keys), Generate new API key, and copy it.
2. On your pc: run `bash bsh/itch.sh` once and paste it when asked. It's saved in ~/.config/butler/env, readable by
   your user only.
3. For GitHub's CI: the repo on github.com, Settings (the repo's tab, not your account's), Secrets and variables,
   Actions, New repository secret. Name it `BUTLER_API_KEY`, paste the key as the secret, Add secret.
	- or with the GitHub cli: `gh secret set BUTLER_API_KEY -R deus0/zoxel`, then paste it
	- a secret can't be read back, only replaced, and pull requests from forks never get it
4. For Codeberg's (its itch workflow, a backup started by hand): the repo's Settings, Actions, Secrets, Add secret,
   the same name.

A key can do anything on the itch account (upload builds, edit pages). If one leaks, revoke it on the same API keys
page, make a new one and replace the secret.

itch doesn't name keys, so note which is which as you make them: in a password manager or a private note, each
place with its key's last few characters (`github: ...a1b2`, `codeberg: ...c3d4`, `pc: ...e5f6`). The API keys
page shows each key, so the one to revoke is the one ending in those characters. On your pc,
`tail -c 6 ~/.config/butler/env` shows its key's end.

## CI
- github actions, .github/workflows/build.yml, ubuntu:24.04 containers (same as docker.sh)
- tests first: each platform's builds wait for its own tests, and nightly releases wait for all of them
	- `test`: every test in 8 shards, `bash bsh/tst.sh all --shard <i>/8 --skip lint_builds` (the builds check what
	  lint_builds does), split by [tests.md](../tests.md)'s times, on linux in software (llvmpipe, opengl es, the
	  packages from `bash bsh/deps.sh --tests`); failed logs are the shard's tst-logs artifact
	- `web_test`: bsh/web_tst.sh's default set in chromium, including the geometry and chunk render smokes
	- `android_test`: an x86_64 test apk on a headless Android emulator, provisioned by the SDK and shell
	  (bsh/android/emulator_tst.sh); bsh/android/tst.sh checks native rendering, then Home/minimize and
	  relaunch/restore. The Android release builds wait for it
	- shards stay as the tests get faster ([plans/tests.md](../plans/tests.md)): more tests keep coming
- `report` (also when tests failed): the shards' results (tst/results_<i>.tsv) merged by bsh/tst_report.sh, a
  summary on the run's page (failures, slowest tests); on master, its files on the `tests` release (results.tsv,
  badge.json, slow.json, meta.json), replaced each run, red days included
	- the readme's badges show them through the pages site: its update workflow pulls them into
	  deus.codeberg.page/tests/ every hour (codeberg.org/deus/pages, update_tests.sh), shields.io won't read
	  github.com files itself
	- CI never commits or pushes to master; the pages site keeps one automatic commit, replaced each update
- every push: then builds vulkan first, windows x64, linux x64, linux arm (github's arm runner,
  natively), android arm and android xr (--xr --vulkan); then opengl, windows x64, linux x64, linux arm, android arm and
  android xr (--xr, OpenXR from bsh/xr.sh);
  uploads the zips and apks as artifacts
	- pull requests from forks run the same; one from this repo's own branch is skipped, its pushes already run
- daily at 03:17 utc: tests and builds master, swaps the nightly release's files (new ones uploaded first, then the old
  ones deleted, the tag moved), skipped if master didn't change
	- start it by hand: actions, build, run workflow, on master
	- then `itch`: the nightly's builds to itch.io, `bash bsh/itch.sh zoxel all` with the BUTLER_API_KEY secret
	  (skipped without it)
- caches ext/ + lib/ and inc/flecs, a lib or flecs script change rebuilds them
- android: android_prepare.sh downloads the sdk, ndk and gradle into and/ (cached), android.sh signs the apk
	- with your key once it's saved as github secrets: bash bsh/android/keys.sh --github (needs gh, github-cli)
		- android_keys.sh makes the key once in ~/.config/zox_keys (android.sh calls it too), back those files up:
		  a lost key means installed apks can't be updated, only reinstalled
	- without the secrets each run makes a new key: the apk installs, but uninstall the old one before updating
- android.sh patches SDL's android-project (copied to and/<game>/) for each build:
	- app id org.<game> (org.zoxel), xr builds org.zoxel.xr, debug builds .debug on the end, the java namespace stays org.libsdl.app
	- versionCode is the build date (20261118), versionName 2026.11.18, so a newer apk updates an older one
	- launcher icons: gam/<game>/android/res/mipmap-*/ic_launcher.png replace sdl's, made from res/textures/game.bmp
	  (the window icon) with a clear background, after changing it: bash bsh/android/icons.sh (needs imagemagick)
- codeberg: forgejo actions, .forgejo/workflows/build.yml, daily at 06:17 utc (after github's), skipped if master
  didn't change, or start it by hand (actions, build, run workflow)
	- builds windows x64 vulkan, linux x64 vulkan and windows x64 opengl there, copies the rest from github's nightly release, then swaps
	  codeberg's nightly release's files as github's does (the tag moved by a git push), the notes say both commits
	- turn on actions: the repo's settings, units, overview, enable actions
	- needs the CODEBERG_TOKEN secret: codeberg, settings, applications, a token with write:repository, saved in
	  the repo's settings, actions, secrets
	- codeberg's hosted runners are small (codeberg-medium: 4 cpus, 8G, ~10 minutes by fair use, no arm), so only three
	  builds run there
	- ubuntu 24.04 as catthehacker/ubuntu:act-24.04 (the actions need node), forgejo's upload/download-artifact
	  forks (github's v4 refuses to run off github)
	- no tests there yet: they don't fit its runners until they're faster ([plans/tests.md](../plans/tests.md))
	- itch: .forgejo/workflows/itch.yml, started by hand only, pushes codeberg's own nightly release to itch.io
	  (its own BUTLER_API_KEY secret), a backup for when github's can't; not daily, so the two don't push over each
	  other's builds

## Todo
- nightly without a rebuild: the latest master run where every job passed, its artifacts released (it builds
  everything again now)
- each shard builds its own test binary (~a minute or two each): one build job, the shards download it
- the pages repo mirrored on GitHub (deus0.github.io, GitHub pages), a backup if one forge dies:
	- each copy updates from its own forge's releases (play/ from its nightly, tests/ from its results), so neither
	  needs the other; Codeberg's tests/ comes from GitHub's results until Codeberg runs its own tests
	- one source for the page itself (index.html), pushed to both as zoxel is
	- the readme's badges point at one of them, switched if it goes
- Codeberg stays independent of GitHub (bans happen): its nightly still releases its own builds when GitHub can't be
  reached, then runs its own tests once they fit its runners
- speed up codeberg's builds (.forgejo/workflows/build.yml), to fit its runners' ~10 minutes and build more there
	- time each step of a run, see where it goes (apt, libs compile, flecs, the build)
	- a prebuilt image with deps.sh's packages, no apt-get each run
	- check its cache works there (ext, lib, inc/flecs), else SDL is compiled every run
	- then build the rest there too: linux x64 opengl, android (gradle and the ndk are slow), linux arm needs an arm
	  runner (a self hosted one?)
- we should put zoxel.bin in a sub folder with the right lib files
- Fix x86 on arm builds
	- add ext/mesa compile to libs-compile.sh
		- builds libEGL.so and libGLESv2.so
	- link lib/mesa to linux-x64 in build.sh
    	- don't package Mesa runtime libraries
- Fix android on arm builds
- Remove the mandatory arguments on ./bsh/android/build.sh
- Make sure to tag docker libs properly as release

## Android
-x Terrain Material doesnt restore on minimize + restore
-x Post Processing Broken
-x Screen Rotation event not working

## Windows
- sdl_mixer is gone (audio is sdl's own, mixed in the engine, see [audio.md](../tech/audio.md)),
  libs-download.sh and libs-compile.sh still fetch and build it
