#include <windows.h>
#include <stdio.h>
#include <string>

#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.System.Profile.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.Popups.h>

using namespace winrt;
using namespace Windows::ApplicationModel::Core;
using namespace Windows::UI::Core;

namespace
{
   struct probe_t
   {
      const wchar_t *dll;
      const wchar_t *what;
   };

   /* Loaded with LoadPackagedLibrary, as RetroArch loads cores. */
   const probe_t probes[] =
   {
      { L"probe_control.dll",    L"control: no imports" },
      { L"probe_winmm_time.dll", L"winmm.dll timeGetTime" },
      { L"probe_winmm_mme.dll",  L"winmm.dll waveOut/midiOut" },
      { L"probe_mm_time.dll",    L"api-ms-win-mm-time-l1-1-0 timeGetTime" },
      { L"probe_mm_mme.dll",     L"api-ms-win-mm-mme-l1-1-0 waveOut/midiOut" },
      { L"probe_winmmbase.dll",  L"winmmbase.dll mmGetCurrentTask" },
   };

   std::wstring os_version()
   {
      try
      {
         auto info = Windows::System::Profile::AnalyticsInfo::VersionInfo();
         unsigned long long v = std::stoull(std::wstring(info.DeviceFamilyVersion()));
         return std::wstring(info.DeviceFamily()) + L" "
            + std::to_wstring((v >> 48) & 0xFFFF) + L"."
            + std::to_wstring((v >> 32) & 0xFFFF) + L"."
            + std::to_wstring((v >> 16) & 0xFFFF) + L"."
            + std::to_wstring(v & 0xFFFF);
      }
      catch (...)
      {
         return L"unknown OS";
      }
   }

   std::wstring run_probes()
   {
      typedef int (__cdecl *probe_fn)(DWORD *);
      std::wstring report = os_version() + L"\n\n";

      for (const probe_t &p : probes)
      {
         HMODULE lib = LoadPackagedLibrary(p.dll, 0);

         if (!lib)
         {
            DWORD err = GetLastError();
            report += L"FAIL  ";
            report += p.what;
            report += L"  (error " + std::to_wstring(err);
            if (err == ERROR_MOD_NOT_FOUND)
               report += L": DLL not found";
            else if (err == ERROR_PROC_NOT_FOUND)
               report += L": function not found";
            report += L")\n";
            continue;
         }

         probe_fn fn  = reinterpret_cast<probe_fn>(GetProcAddress(lib, "probe"));
         DWORD vals[2] = { 0, 0 };
         int n         = fn ? fn(vals) : -1;

         report += L"OK    ";
         report += p.what;
         if (n < 0)
            report += L"  (probe() not exported)";
         for (int i = 0; i < n; i++)
            report += L"  " + std::to_wstring(vals[i]);
         report += L"\n";
      }
      return report;
   }

   void save_report(std::wstring const &report)
   {
      try
      {
         std::wstring path = std::wstring(Windows::Storage::ApplicationData::Current()
               .LocalFolder().Path()) + L"\\winmm-probe.txt";
         FILE *f = NULL;
         if (_wfopen_s(&f, path.c_str(), L"w, ccs=UTF-8") == 0 && f)
         {
            fputws(report.c_str(), f);
            fclose(f);
         }
      }
      catch (...)
      {
      }
   }
}

struct App : implements<App, IFrameworkViewSource, IFrameworkView>
{
   IFrameworkView CreateView() { return *this; }
   void Initialize(CoreApplicationView const &) { }
   void Load(hstring const &) { }
   void Uninitialize() { }
   void SetWindow(CoreWindow const &) { }

   void Run()
   {
      CoreWindow window  = CoreWindow::GetForCurrentThread();
      std::wstring report;

      window.Activate();
      report = run_probes();
      save_report(report);
      Windows::UI::Popups::MessageDialog(report, L"winmm probe").ShowAsync();
      window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessUntilQuit);
   }
};

int __stdcall wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
   CoreApplication::Run(make<App>());
   return 0;
}
