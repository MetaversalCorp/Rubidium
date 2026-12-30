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

#ifndef RUBIDIUM_SHELL_APPNATIVE_H
#define RUBIDIUM_SHELL_APPNATIVE_H

namespace RUBIDIUM
{
   class APPNATIVE : public APP
   {
   private:
      class Impl;
      Impl* m_pImpl;

   public:
      static APPNATIVE* GetInstance ();

      int Run ();

      // The URL this launch opens in place of the homepage. Set before Run ().
      void Url_Launch (const std::string& sUrl);

   private:
      APPNATIVE ();
      ~APPNATIVE ();

      APPNATIVE (const APPNATIVE&)     = delete; // Prevent Clone
      void operator=(const APPNATIVE&) = delete; // Prevent Assignment
   };
}

#endif // RUBIDIUM_SHELL_APPNATIVE_H
