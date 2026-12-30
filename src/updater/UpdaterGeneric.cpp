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
#elif !defined(_WIN32) && !defined(__ANDROID__) && !defined(RUBIDIUM_IOS)
#include <unistd.h>
#endif

namespace fs = std::filesystem;

using namespace RUBIDIUM;

UPDATER_NATIVE::UPDATER_NATIVE (IUPDATER* pNotify) :
   UPDATER (pNotify)
{
}

UPDATER_NATIVE::~UPDATER_NATIVE ()
{
}

void UPDATER_NATIVE::RunCheck (const std::string& sCurrentVersion, bool bForce)
{
   std::string sExe = SetupExePath ();
   if (sExe.empty ())
      return;

   std::string sCmd = "\"" + sExe + "\" --check " + sCurrentVersion;
   if (bForce)
      sCmd += " --force";

   // Run synchronously (no trailing '&'). RunCheck executes on the updater
   // worker thread, and the poller inspects Updates.json immediately after
   // this returns -- so we must wait for RubidiumSetup to finish writing the
   // staged entry, mirroring the Win32 WaitForSingleObject behavior.
   std::system (sCmd.c_str ());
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
