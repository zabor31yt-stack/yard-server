# Yard server

Code of the small game server for Intel Macs, built on the [FOnline engine](https://github.com/cvet/fonline) (MIT).

**Only code belongs here.** No graphics, sounds, maps, keys or passwords: this repository is open to everyone.
The game itself lives in a separate private repository; when a file below changes there, copy it here:

`CMakeLists.txt`, `CMakePresets.json`, `generate_config.py`, `FOnlineMinimalMultiplayer.fomain`, `SourceExt/`, `patches/engine-local-demo.patch`, `web/page-server.cpp` and the `Engine` commit.

Every push builds `mac-server` (two programs: `FOMM_ServerHeadless` and `page-server`). It is at the bottom of the run page, under Artifacts.
The build runs only while the repository is public, because Mac runners are free there.
