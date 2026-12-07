/* Each build of this file imports one function set from one DLL, the way
 * a libretro core imports winmm.dll, so loading it shows whether that DLL
 * resolves on the device. */

typedef unsigned long DWORD;
typedef unsigned int UINT;

#if defined(PROBE_TIME)
__declspec(dllimport) DWORD __stdcall timeGetTime(void);
#elif defined(PROBE_MME)
__declspec(dllimport) UINT __stdcall waveOutGetNumDevs(void);
__declspec(dllimport) UINT __stdcall midiOutGetNumDevs(void);
#elif defined(PROBE_BASE)
__declspec(dllimport) DWORD __stdcall mmGetCurrentTask(void);
#endif

__declspec(dllexport) int __cdecl probe(DWORD *out)
{
#if defined(PROBE_TIME)
   out[0] = timeGetTime();
   return 1;
#elif defined(PROBE_MME)
   out[0] = waveOutGetNumDevs();
   out[1] = midiOutGetNumDevs();
   return 2;
#elif defined(PROBE_BASE)
   out[0] = mmGetCurrentTask();
   return 1;
#else
   return 0;
#endif
}
