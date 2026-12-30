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

#include "inspector/storage/Storage.h"

namespace RUBIDIUM
{

const char* IW_STORAGE::s_sRml =
R"rml(
<div id="storage-containers" class="panel-sidebar"></div>
<div id="storage-preview" class="panel-main" style="display: flex; flex-direction: column;"></div>
)rml";

const FN_CREATEWIDGET IW_STORAGE::s_afnCreateWidget[kWIDGET_COUNT] =
{
   IW_STORAGE_CONTAINERS::Create,
   IW_STORAGE_PREVIEW::Create,
};

IW_STORAGE::IW_STORAGE ()
{
}

IW_STORAGE::~IW_STORAGE ()
{
}

bool IW_STORAGE::Initialize (Rml::Element* pContainer)
{
   bool bResult = false;

   m_pContainer = pContainer;

   if (m_pContainer)
   {
      m_pContainer->SetInnerRML (s_sRml);

      bResult = CreateWidgets (s_afnCreateWidget, kWIDGET_COUNT);
   }

   return bResult;
}

IW_STORAGE_CONTAINERS* IW_STORAGE::Containers () const { return static_cast<IW_STORAGE_CONTAINERS*> (Widget (kWIDGET_CONTAINERS)); }
IW_STORAGE_PREVIEW*    IW_STORAGE::Preview ()    const { return static_cast<IW_STORAGE_PREVIEW*>    (Widget (kWIDGET_PREVIEW)); }

} // namespace RUBIDIUM
