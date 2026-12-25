#!/bin/sh
# Builds dragon_gfx.dll without the Windows SDK (clang + lld-link, import libs from .def files)
set -e
cd "$(dirname "$0")"
mkdir -p out
printf 'LIBRARY kernel32.dll\nEXPORTS\nLoadLibraryA@4\nGetModuleHandleA@4\nGetProcAddress@8\nGetSystemDirectoryA@8\nGetModuleFileNameA@12\nVirtualProtect@16\nQueryPerformanceCounter@4\nQueryPerformanceFrequency@4\nGetPrivateProfileIntA@16\nGetPrivateProfileStringA@24\nCreateFileA@28\nWriteFile@20\nCloseHandle@4\nGetFileAttributesA@4\nGetCurrentProcessId@0\nWritePrivateProfileStringA@16\nSleep@4\nWaitForSingleObject@8\nVirtualAlloc@16\nCreateThread@24\nOpenThread@12\nSuspendThread@4\nResumeThread@4\nGetThreadContext@8\nGetCurrentThreadId@0\nCreateToolhelp32Snapshot@8\nThread32First@8\nThread32Next@8\nVirtualQuery@12\nReadFile@20\nSetFilePointer@16\nVirtualFree@12\nGetTickCount@0\nCreateDirectoryA@8\nGetLocalTime@4\n' > out/kernel32.def
printf 'LIBRARY user32.dll\nEXPORTS\nGetAsyncKeyState@4\nGetForegroundWindow@0\nGetWindowThreadProcessId@8\nwsprintfA\nGetWindowLongA@8\nSetWindowLongA@12\nSetWindowPos@28\nGetWindowRect@8\nMonitorFromWindow@8\nGetMonitorInfoA@8\nGetSystemMetrics@4\nClipCursor@4\nGetClientRect@8\nClientToScreen@8\nMapVirtualKeyA@8\nGetKeyNameTextA@12\n' > out/user32.def
llvm-dlltool -m i386 -k -d out/kernel32.def -l out/kernel32.lib
llvm-dlltool -m i386 -k -d out/user32.def -l out/user32.lib
printf 'LIBRARY winmm.dll\nEXPORTS\ntimeBeginPeriod@4\n' > out/winmm.def
llvm-dlltool -m i386 -k -d out/winmm.def -l out/winmm.lib
printf 'LIBRARY advapi32.dll\nEXPORTS\nRegCreateKeyExA@36\nRegSetValueExA@24\nRegCloseKey@4\nRegOpenKeyExA@20\nRegQueryValueExA@24\n' > out/advapi32.def
llvm-dlltool -m i386 -k -d out/advapi32.def -l out/advapi32.lib
clang --target=i686-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector -mno-stack-arg-probe -msse2 \
      -Wall -Wno-unused-parameter -c dragon_gfx.c -o out/dragon_gfx.obj
lld-link /dll /entry:DllMain /nodefaultlib /subsystem:windows /machine:x86 /safeseh:no /dynamicbase /nxcompat \
      /export:Direct3DCreate8=_Direct3DCreate8@4 /export:DG_Register=_DG_Register@4 /export:DG_HudHidden=_DG_HudHidden@0 out/dragon_gfx.obj out/kernel32.lib out/user32.lib out/winmm.lib out/advapi32.lib \
      /out:out/dragon_gfx.dll /map:out/dragon_gfx.map
echo OK
