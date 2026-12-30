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

#ifndef RUBIDIUM_INSPECTOR_COMMON_BUTTON_H
#define RUBIDIUM_INSPECTOR_COMMON_BUTTON_H

#include "inspector/InspectorRml.h"

namespace RUBIDIUM
{
   class IW_BUTTON : public INSPECTOR_WIDGET, public Rml::EventListener
   {
   public:
      enum eBEHAVIOR
      {
         kTOGGLE,
         kCLICK
      };

      class IW_BUTTON_DATA : public INSPECTOR_WIDGET_DATA
      {
      public:
         IW_BUTTON_DATA (const char* sId, const char* sIcon, eBEHAVIOR eBehavior);

         INSPECTOR_WIDGET* CreateWidget () override;

      public:
         const char*       sId;
         const char*       sIcon;
         eBEHAVIOR         eBehavior;
      };

   public:
      IW_BUTTON (const IW_BUTTON_DATA* pBD);
      ~IW_BUTTON () override;

      const char* Id         ()                         override;
      bool        Initialize (Rml::Element* pContainer) override;

      bool IsActive () const;
      void SetActive (bool bActive);

      void ProcessEvent (Rml::Event& Event) override;

   private:
      const char* m_sId;
      const char* m_sIcon;
      eBEHAVIOR   m_eBehavior;
      bool        m_bActive;
   };
} // namespace RUBIDIUM

#endif // RUBIDIUM_INSPECTOR_COMMON_BUTTON_H
