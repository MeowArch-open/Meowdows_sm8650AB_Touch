#!/bin/bash
set -eu
cd "$(dirname "$0")"
k=${WDK_ROOT:-/tmp/zwdk/c}
i=$k/Include/10.0.26100.0
l=$k/Lib/10.0.26100.0/km/ARM64
python ../display/runtime/overlay15.py "$k" >overlay.json
clang-cl /clang:-Wno-invalid-token-paste /clang:-ivfsoverlay /clang:overlay.json /clang:-Wno-nonportable-include-path --target=aarch64-pc-windows-msvc /c /O2 /Zl /kernel /W3 /D_ARM64_ /DARM64 /D_KERNEL_MODE /DNTDDI_VERSION=0x0A00000C /D_WIN32_WINNT=0x0A00 /DKMDF_VERSION_MAJOR=1 /DKMDF_VERSION_MINOR=15 /I"$i/km" /I"$i/shared" /I"$i/km/crt" /I"$k/Include/wdf/kmdf/1.15" driver.c
lld-link /tsaware:no /driver:wdm /base:0x180000000 /filealign:4096 /release /subsystem:native,10.00 /machine:arm64 /entry:FxDriverEntry /nodefaultlib /out:driver.sys driver.obj /libpath:"$l" /libpath:"$k/Lib/wdf/kmdf/ARM64/1.15" wdfdriverentry.lib wdfldr.lib ntoskrnl.lib libcntpr.lib hal.lib bufferoverflowfastfailk.lib
source userflags.sh
ccuser input.c -o input.obj
for lib in kernel32 user32 ntdll; do
 printf 'LIBRARY %s.dll\nEXPORTS\n' "$lib" >"$lib.def"
 case "$lib" in
  kernel32) echo CloseHandle CreateFileW DeviceIoControl ExitProcess FlushFileBuffers GetLastError GetStdHandle GetTickCount SetConsoleCtrlHandler Sleep WriteFile lstrlenA;;
  user32) echo EnumDisplaySettingsW GetAsyncKeyState InitializeTouchInjection InjectTouchInput SetProcessDPIAware wsprintfA;;
  ntdll) echo memcpy;;
 esac |tr ' ' '\n' >>"$lib.def"
 llvm-dlltool -m arm64 -d "$lib.def" -l "$lib.lib"
done
lld-link /nodefaultlib /machine:arm64 /subsystem:console /entry:start /out:input.exe input.obj kernel32.lib user32.lib ntdll.lib
