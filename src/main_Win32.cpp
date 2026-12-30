// Copyright 2026 Metaversal Corporation
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "shell/App.h"
#include "shell/WinUtils.h"
#include "cli/MsfCli.h"

// REMOVE THIS
#define TEMPORARY_CONSOLE_WINDOW

int WINAPI WinMain (_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine, _In_ int nShowCmd)
{
   int nResult;

   if (RUBIDIUM::MSF_CLI::IsCommand (__argc, __argv))
   {
      // Rubidium is a GUI-subsystem executable, so it has no console of its own.
      // If the caller already gave it usable stdout (a redirection to a file or
      // a pipe), leave it alone so "Rubidium --verify x.msf > log.txt" and piping
      // work. Otherwise attach to the invoking console (or allocate one) and
      // route stdout/stderr there so the CLI output is visible.
      HANDLE hStdout = GetStdHandle (STD_OUTPUT_HANDLE);
      bool bHaveStdout = (hStdout != nullptr  &&  hStdout != INVALID_HANDLE_VALUE  &&  GetFileType (hStdout) != FILE_TYPE_UNKNOWN);

      if (!bHaveStdout)
      {
         if (AttachConsole (ATTACH_PARENT_PROCESS) == FALSE)
            AllocConsole ();

         FILE* pConsole;
         freopen_s (&pConsole, "CONOUT$", "w", stdout);
         freopen_s (&pConsole, "CONOUT$", "w", stderr);
      }

      nResult = RUBIDIUM::MSF_CLI::Run (__argc, __argv);
   }
   else
   {
      RUBIDIUM::APPNATIVE* pApp = RUBIDIUM::APPNATIVE::GetInstance ();

#ifdef TEMPORARY_CONSOLE_WINDOW
      nlohmann::json& jSettings = pApp->SettingToJSON ();

      bool bConsole = jSettings["developer"].value ("console", false);

      // When launched from cmd, reuse that console so "cmd /k Rubidium.exe" shows output.
      if (AttachConsole (ATTACH_PARENT_PROCESS) != FALSE)
         bConsole = true;
      else if (bConsole)
         AllocConsole ();

      if (bConsole)
      {
         FILE* pConsole;
         freopen_s (&pConsole, "CONOUT$", "w", stdout);
         freopen_s (&pConsole, "CONOUT$", "w", stderr);
      }
#endif

      // Explorer passes the .msf file the user opened as the first argument.
      int     nArgc  = 0;
      LPWSTR* aArgvW = CommandLineToArgvW (GetCommandLineW (), &nArgc);

      if (aArgvW)
      {
         if (nArgc > 1  &&  aArgvW[1][0] != L'-')
            pApp->Url_Launch (RUBIDIUM::WINUTILS::FileUrl (aArgvW[1]));

         LocalFree (aArgvW);
      }

      nResult = pApp->Run ();
   }

   return nResult;
}
