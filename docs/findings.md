# Findings

What is known about `libzamf1.so` and the game data so far.

## The APK

Zombies Ate My Friends 2.0.0 for Android, package `com.glu.zamf1`, versionCode 200, build
`ZAMF1_20140306-111434-rea4b195` (`res/raw/build.dat`). Signed with Glu Mobile's certificate (SHA-256
`59:26:FF:8C:3A:17:D1:63:D2:94:2D:4A:BE:B5:53:C2:49:63:8C:71:F8:AD:7F:A6:2E:85:84:1D:B0:4B:2C:9F`). Every file
matches its signed digest.

| File | Size | Contents |
|---|---|---|
| `lib/armeabi/libzamf1.so` | 4,190,440 | Game and engine, ARMv5TE ELF, almost all Thumb code |
| `classes.dex` | 6,296,000 | Java: Glu's activity, renderer and store glue plus third-party SDKs |
| `assets/data.blpk` | 39,487,336 | Game data, a `BLFFBLPK` container |
| `assets/data_load.blpk` | 141,124 | Data for the loading screen, same container |
| `assets/ZAMF_*.wav`, `*.mp3` | | Sound effects and music, stored as plain files |
| `res/raw/properties.dat` | 2,032 | Unknown, high entropy (likely encrypted or compressed settings) |

## Native library

- Sections: `.text` 0x7be08 size 0x2c0310 (2.88 MB), `.rodata` 0x5424c, `.data.rel.ro` 0x3d4c, `.bss` 0x5abb8.
- `.dynsym` exports 8,972 functions covering 1.80 MB of `.text`; 8,802 of them are Thumb. The rest of `.text`
  (about 1.08 MB) is static functions without exported names.
- Built with `GCC: (GNU) 4.6.x-google 20120106 (prerelease)` from the Android NDK, ARMv5TE, soft-float calling
  convention, Itanium C++ ABI, GNU libstdc++ (`__gnu_cxx` symbols, no STLport or libc++).
- Links against `libc`, `libm`, `libdl`, `liblog`, `libz`, `libssl`, `libcrypto`, `libGLESv2`, `libOpenSLES`,
  `libandroid`, `libstdc++`.
- The engine is Glu's Blammo engine (from Blammo Games, Toronto, bought by Glu in 2011): classes prefixed `bl`
  (`blHashTable`, `blDynamicPool`, `blEventHandler`, `blPopup`, `blTimer`, `blSceneObject`, `blRenderManager`) and
  a C API prefixed `Bl` (`BlSpriteRenderer_*`, `BlResourceMgr_*`, `BlTextManager_*`, `BlQuests_*`). Static C
  helpers are prefixed `L_`.
- Game code: `ZombieGame`, `EpisodeManager`, `DPlayer`, `DEnemy`, `DZombie`, `DMerchant`, `Pet`, `ZF*` / `zf*`
  managers and controllers, menu states (`MainMenuState`, `InventoryState`, `CustomizationState`, `WorkshopState`),
  HUDs (`TodoHud`, `EnemyHud`, `ChatHud`, `EventHud`), `CardFactory`, `LootManager`, `ZFMultiplayer`.
- Upstream code inside the library: libjson (`JSONNode`, `internalJSONNode`, `JSONWorker`, C API `json_*`),
  `fastdelegate`, the C++ standard library and libgcc's ARM EABI helpers. All of it is counted.

## Boot path

The Java activity `com.glu.blammo.Blammo` and renderer `com.glu.blammo.BlammoRenderer` call into the library
through 24 exported `Java_com_glu_blammo_*` natives: `BlammoRenderer_AppCreate` first, then `AppUpdate` and
`AppRender` every frame, `AppTouchDown/Up/Move`, `AppPause`, `AppResume`, `AppDestroy`, `AndroidEvent`, keyboard
input, Facebook callbacks, and the store, notification and social callbacks on `Blammo` and
`ASocialBlammoEnvironment`. A host launcher drives the game by making the same calls.

## Java side

`classes.dex` has 36,514 methods with code, 1,840,628 bytes of Dalvik code (`progress/methods.csv`). By package:
Google (Guava, Play services) 17,091, Flurry 7,750, Android support library 2,789, Glu 1,504, SessionM 1,335,
Apache 1,276, Amazon 1,058, Tapjoy 954, Chartboost 839, PlayHaven 494, then AdColony, Facebook, InMobi, Millennial
Media, MobileAppTracker and others.
