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

#ifndef RUBIDIUM_UPDATER_UPDATERWND_H
#define RUBIDIUM_UPDATER_UPDATERWND_H

#include "Updater.h"

namespace RUBIDIUM
{
   class UPDATER_NATIVE : public UPDATER
   {
   public:
      UPDATER_NATIVE (IUPDATER* pNotify);
      ~UPDATER_NATIVE ();

      bool Check_Open   (const std::string& sCurrentVersion, const std::string& sSkippedVersion) override;
      bool Check_Exited (bool& bSuccess) override;
      void Check_Close  () override;

   protected:
      std::string SetupExePath () const override;

   private:
      void*          m_hProcess;
   };
}

#endif // RUBIDIUM_UPDATER_UPDATERWND_H
