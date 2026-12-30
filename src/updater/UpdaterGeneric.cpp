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

#include "updater/UpdaterGeneric.h"
#include "shell/AppFrame.h"
#include "Brand.h"

#if defined(__APPLE__) && !defined(RUBIDIUM_IOS)
#include <mach-o/dyld.h>
#endif

#include <sys/wait.h>
#include <unistd.h>

namespace fs = std::filesystem;

using namespace RUBIDIUM;

UPDATER_NATIVE::UPDATER_NATIVE (IUPDATER* pNotify) :
   UPDATER (pNotify),
   m_nPid (-1)
{
}

UPDATER_NATIVE::~UPDATER_NATIVE ()
{
   StopBackgroundCheck ();
}

bool UPDATER_NATIVE::Check_Open (const std::string& sCurrentVersion, const std::string& sSkippedVersion)
{
   std::string sExe = SetupExePath ();

   if (!sExe.empty ())
   {
      std::vector<char*> apArg;
      std::string        sCheck   = "--check";
      std::string        sVersion = sCurrentVersion;
      std::string        sSkip    = "--skip";
      std::string        sSkipped = sSkippedVersion;

      apArg.push_back (&sExe[0]);
      apArg.push_back (&sCheck[0]);
      apArg.push_back (&sVersion[0]);

      if (!sSkipped.empty ())
      {
         apArg.push_back (&sSkip[0]);
         apArg.push_back (&sSkipped[0]);
      }

      apArg.push_back (nullptr);

      m_nPid = fork ();

      // The child of a threaded process may only make async-signal-safe calls.
      // Its own session keeps a check that outlives the app clear of the
      // terminal the app was started from.
      if (m_nPid == 0)
      {
         setsid ();
         execv (apArg[0], apArg.data ());
         _exit (127);
      }
   }

   return m_nPid > 0;
}

bool UPDATER_NATIVE::Check_Exited (bool& bSuccess)
{
   int   nStatus = 0;
   pid_t nPid    = waitpid (m_nPid, &nStatus, WNOHANG);
   bool  bResult = (nPid != 0);

   if (bResult)
      bSuccess = (nPid == m_nPid  &&  WIFEXITED (nStatus)  &&  WEXITSTATUS (nStatus) == 0);

   return bResult;
}

void UPDATER_NATIVE::Check_Close ()
{
   m_nPid = -1;
}

std::string UPDATER_NATIVE::SetupExePath () const
{
   std::string sResult;

#if defined(__APPLE__) && !defined(RUBIDIUM_IOS)
   char szPath[4096] = {};
   uint32_t nSize = sizeof (szPath);
   if (_NSGetExecutablePath (szPath, &nSize) == 0)
   {
      std::string sExeDir = fs::path (szPath).parent_path ().string ();
      std::string sCandidate = sExeDir + "/" PRODUCT_NAME_SETUP;
      if (fs::exists (sCandidate))
         sResult = sCandidate;
   }
#elif !defined(_WIN32) && !defined(__ANDROID__) && !defined(RUBIDIUM_IOS)
   char szPath[4096] = {};
   ssize_t nLen = readlink ("/proc/self/exe", szPath, sizeof (szPath) - 1);

   if (nLen > 0)
   {
      szPath[nLen] = '\0';
      std::string sCandidate = fs::path (szPath).parent_path ().string () + "/" PRODUCT_NAME_SETUP;
      if (fs::exists (sCandidate))
         sResult = sCandidate;
   }
#else
   sResult = "./" PRODUCT_NAME_SETUP;
#endif

   return sResult;
}
