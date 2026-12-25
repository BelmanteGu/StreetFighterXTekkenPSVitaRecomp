# Building Street Fighter X Tekken

You need Linux x86_64, `clang`, Python 3 (with Pillow, NumPy and fontTools), `ffmpeg`, and the Android SDK, NDK and a JDK.
`tools/setup-android-toolchain.sh` links the project to them and builds SDL3, zlib and FFmpeg for arm64.

## The game

1. Put your decrypted dump in `dump-original/app/PCSE00005`.
2. `cd nativ && ./vitarecomp add ../dump-original/app/PCSE00005` imports it, analyses it and recompiles it to C.

## The launcher's art

It comes from your copy and stays in `private/` (git-ignored).

1. `tools/eaf.py`, `tools/gfx_ttf.py` and `tools/awb.py` extract the art, the fonts and the sound into `work/`.
2. Take the menu backgrounds into `private/scenes/` (frames 888 = `title`, 1380 = `menu`, 1968 = `options`):
   `tools/pc_run.sh 2060 12 "700-706:4000,800-806:8,900-906:4000,1000-1006:8,1100-1106:4000,1520-1526:80,1560-1566:4000,1700-1706:4000,1800-1805:10,1840-1845:10,1880-1886:4000"`
3. `tools/port_assets.py .` makes the launcher with the game's art, fonts and sound.

## The APK

`tools/build-apk.sh` makes `apk/dev/StreetFighterXTekken-dev.apk` (without the game's files: the app asks for your copy) and installs it on the phone connected by USB.
Arguments are settings for the game: `tools/build-apk.sh RECOMP_PERF_LOG=1`.

`tools/lim.sh` runs the build with at most 3 GB of memory, so it does not take the computer down (`LIM_MEM` changes it).

## Measuring on the phone

`tools/phone.sh start`, `press`, `fps`, `shot` and `stop` drive the game over adb (port in `ANDROID_ADB_SERVER_PORT`, 5038 by default).

## Never commit

`dump-original/`, `private/`, `work/` and `apk/` hold the game or what is made from it. They are in `.gitignore`: keep them there.
