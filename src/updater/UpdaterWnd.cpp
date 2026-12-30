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

#include "pch.h"

#include "updater/UpdaterWnd.h"
#include "Brand.h"

using namespace RUBIDIUM;

namespace fs = std::filesystem;

UPDATER_NATIVE::UPDATER_NATIVE (IUPDATER* pNotify) :
   UPDATER (pNotify),
   m_hProcess (nullptr)
{
}

UPDATER_NATIVE::~UPDATER_NATIVE ()
{
   StopBackgroundCheck ();
}

bool UPDATER_NATIVE::Check_Open (const std::string& sCurrentVersion, const std::string& sSkippedVersion)
{
   bool        bResult = false;
   std::string sExe = SetupExePath ();
   std::string sCmd = "\"" + sExe + "\" --check " + sCurrentVersion;
   STARTUPINFOA pSi = {};
   PROCESS_INFORMATION pPi = {};

   if (!sSkippedVersion.empty ())
      sCmd += " --skip \"" + sSkippedVersion + "\"";

   pSi.cb = sizeof (pSi);

   if (CreateProcessA (nullptr, const_cast<char*> (sCmd.c_str ()), nullptr, nullptr, FALSE, CREATE_NO_WINDOW | DETACHED_PROCESS,nullptr, nullptr, &pSi, &pPi) != FALSE)
   {
      CloseHandle (pPi.hThread);

      m_hProcess = pPi.hProcess;
      bResult    = true;
   }

   return bResult;
}

bool UPDATER_NATIVE::Check_Exited (bool& bSuccess)
{
   bool bResult = (WaitForSingleObject (m_hProcess, 0) != WAIT_TIMEOUT);

   if (bResult)
   {
      DWORD dwExitCode = 1;

      bSuccess = (GetExitCodeProcess (m_hProcess, &dwExitCode) != FALSE  &&  dwExitCode == 0);
   }

   return bResult;
}

void UPDATER_NATIVE::Check_Close ()
{
   if (m_hProcess != nullptr)
   {
      CloseHandle (m_hProcess);
      m_hProcess = nullptr;
   }
}

std::string UPDATER_NATIVE::SetupExePath () const
{
   std::string sResult;
   char szPath[MAX_PATH] = {};

   if (GetModuleFileNameA (nullptr, szPath, MAX_PATH))
   {
      std::string sExeDir = fs::path (szPath).parent_path ().string ();
      std::string sCandidate = sExeDir + "\\" PRODUCT_SETUP_EXE;
      if (fs::exists (sCandidate))
         sResult = sCandidate;
   }

   return sResult;
}

