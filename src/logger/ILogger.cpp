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

#include "ILogger.h"

#ifdef __ANDROID__
#include <android/log.h>
#endif

ILOGGER_NATIVE::ILOGGER_NATIVE (bool bUseStdOut) :
   m_bUseStdOut (bUseStdOut)
{

}

void ILOGGER_NATIVE::onMessage (std::string& sLine)
{
   if (m_bUseStdOut)
      onMessage_StdOut (sLine);
   else onMessage_File (sLine);
}

void ILOGGER_NATIVE::onMessage_File (std::string& sLine)
{
   std::ofstream file;
   file.open ("log.txt", std::ios::app); // std::ios::app ensures append mode

   if (file)
   {
      // Append text with newline
      file << sLine << std::endl;

      file.close ();

   }
}

void ILOGGER_NATIVE::onMessage_StdOut (std::string& sLine)
{
#ifdef __ANDROID__
   __android_log_print (ANDROID_LOG_INFO, "Rubidium", "%s", sLine.c_str ());
#else
   std::printf ("%s\n", sLine.c_str ());

#ifndef RUBIDIUM_PLATFORM_WINDOWS
   fflush (stdout);
#endif
#endif
}

