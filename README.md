# Meowdows_sm8650AB_Touch

Windows on ARM touch input drivers for SM8650-AB devices.

**[Redmi K80 · zorn](https://github.com/MeowArch-open/Meowdows_sm8650AB_Touch/tree/zorn)** · [All branches](https://github.com/MeowArch-open/Meowdows_sm8650AB_Touch/branches)

Use `git switch zorn` after cloning to get the complete device checkout. The branch includes its shared sources.

## Overview

The touch controller, GPIO wiring, power sequence and coordinate map depend on the panel assembly. Choose the board branch for its KMDF driver, HID reports and test harness.

This repository distributes source only. The build does not sign, install or flash anything. Hardware testing and signing require a separate deployment environment.
