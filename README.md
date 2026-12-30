# Meowdows_sm8650AB_Touch

Windows on ARM touch input drivers for SM8650-AB devices.

## Redmi K80 · zorn

The FT3683 uses the K80 panel wiring and coordinate map. `bash build.sh` runs the contact, GPIO transfer and HID tests before compiling the ZT42 KMDF/VHF driver. `touch/native` contains ztouch.sys after the build, its INF source and the ZRN0042 ACPI fragment. See `touch/power41.inc` for the pre-OS setup template.

`bash build.sh --legacy` also builds the previous user-space injection path. Do not run that path alongside the native driver.

## Overview

The touch controller, GPIO wiring, power sequence and coordinate map depend on the panel assembly. Choose the board branch for its KMDF driver, HID reports and test harness.

### Windows cross-build

Use a case-sensitive Linux checkout, Bash, Python 3, Clang with clang-cl, LLD, llvm-dlltool and the Windows SDK/WDK 10.0.26100.0 ARM64. Point `WDK_ROOT` and `ZORN_WDK` at the kit directory containing Include and Lib. The scripts default to `/tmp/zwdk/c`. KMDF targets additionally use the 1.15 headers and ARM64 libraries. The helper applications use MinGW headers from `/usr/x86_64-w64-mingw32/include`. ASL checks require iasl.

This repository distributes source only. The build does not sign, install or flash anything. Hardware testing and signing require a separate deployment environment.
