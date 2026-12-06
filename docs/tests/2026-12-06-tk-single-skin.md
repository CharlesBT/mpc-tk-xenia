# XENIA single-skin checks

## Windows ARM64 build and SDK package

- Version 1.2.0, VST UID XenA. The Release link rebuilt the plugin entry point against the existing engine libraries for AArch64 GNU/Linux.
- Package TK-XENIA-1.2.0-mpc-sdk-arm64.zip, SHA-256 2ec752dc00273c43c0a8068a77554b5e1b5833e50938a5eefaddf7aad0ca1070.
- Module VST/xenia-arm64.so, SHA-256 413c83a5f99b90a9deb6862a9fa282bc5f5055293b321b95b4db3f030127a8ad.
- ARM64 package validation passed with 0 errors, 264 warnings. ZIP integrity, binary identity, ELF architecture and exported VST entry point passed.

## UI-01

Pass. Classic. 14 tabs, 902 PNG files, and identical Q-Link maps. All retained visible controls and hitboxes matched Classic in the previous SDK package. Slot 346 remains reserved. Every referenced PNG was present.

## MPC One Gen 2

Ticket 156. Replacement passed installed binary SHA-256, active skin inventory and preservation of 26 user files. 904 skin files matched the SDK archive. Firmware 3.10.1.12. Previous installation backed up at /storage/.xenia-tk.XX4zWFmx/previous.

- AUD-01 Blocked. Non-silent output was not verified.
- REL-01 Blocked. Installed and checked SHA-256 on disk. MPC service restarted. Evidence: D:\SOURCES\2_PROJECTS\mpc\.tmp\runs\tk-arm64\2026-12-06-single-skin-01\logs\xenia-install.log Application loading and project playback require confirmation.
- UI-02 Blocked. The plug-in editor was not exercised in the MPC application.
- PAR-02 Blocked. Physical Q-Links were unavailable to this installation session.
- STA-04 Blocked. Project recall and automation in the MPC application require confirmation.

Project replay, ticket 163. REPLAY restore 1, state 7959 bytes, 16 MIDI events, 7.424 seconds, peak -8.633 dBFS, rms -25.788 dBFS
