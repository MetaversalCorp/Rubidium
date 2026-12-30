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

#include "inspector/console/Console.h"

namespace RUBIDIUM
{

const char* IW_CONSOLE::s_sRml =
R"rml(
<div id="console-toolbar" class="panel-toolbar"></div>
<div id="console-body"    class="panel-body"></div>
)rml";

const FN_CREATEWIDGET IW_CONSOLE::s_afnCreateWidget[kWIDGET_COUNT] =
{
   IW_CONSOLE_TOOLBAR::Create,
   IW_CONSOLE_BODY::Create,
};

IW_CONSOLE::IW_CONSOLE ()
{
}

IW_CONSOLE::~IW_CONSOLE ()
{
}

bool IW_CONSOLE::Initialize (Rml::Element* pContainer)
{
   bool bResult = false;

   m_pContainer = pContainer;

   if (m_pContainer)
   {
      m_pContainer->SetInnerRML (s_sRml);

      bResult = CreateWidgets (s_afnCreateWidget, kWIDGET_COUNT);

      if (bResult)
      {
         auto* pToolbar = static_cast<IW_CONSOLE_TOOLBAR*> (Widget (kWIDGET_TOOLBAR));
         auto* pBody    = static_cast<IW_CONSOLE_BODY*>    (Widget (kWIDGET_BODY));

         if (pToolbar  &&  pBody)
            pToolbar->SetEntries (pBody->Entries ());
      }
   }

   return bResult;
}

} // namespace RUBIDIUM
