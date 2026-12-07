@echo off
rem Run from a VS x64 developer prompt, in this directory.
if not exist probes mkdir probes
if not exist obj mkdir obj

lib /nologo /machine:x64 /def:defs\winmm.def /out:obj\winmm.lib || exit /b 1
lib /nologo /machine:x64 /def:defs\mm_time.def /out:obj\mm_time.lib || exit /b 1
lib /nologo /machine:x64 /def:defs\mm_mme.def /out:obj\mm_mme.lib || exit /b 1
lib /nologo /machine:x64 /def:defs\winmmbase.def /out:obj\winmmbase.lib || exit /b 1

call :probe control PROBE_NONE || exit /b 1
call :probe winmm_time PROBE_TIME obj\winmm.lib || exit /b 1
call :probe winmm_mme PROBE_MME obj\winmm.lib || exit /b 1
call :probe mm_time PROBE_TIME obj\mm_time.lib || exit /b 1
call :probe mm_mme PROBE_MME obj\mm_mme.lib || exit /b 1
call :probe winmmbase PROBE_BASE obj\winmmbase.lib || exit /b 1

dir /b probes
exit /b 0

:probe
cl /nologo /c /O1 /GS- /Zl /D%2 probe.c /Foobj\%1.obj || exit /b 1
link /nologo /dll /noentry /nodefaultlib /machine:x64 /out:probes\probe_%1.dll obj\%1.obj %3 || exit /b 1
exit /b 0
