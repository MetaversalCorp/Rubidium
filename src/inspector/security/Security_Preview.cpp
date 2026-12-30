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

#include "inspector/security/Security.h"

namespace RUBIDIUM
{

static const char* s_sRml =
R"rml(
<div class="placeholder-icon">&#xE897;</div>
<div class="placeholder">Security Under Construction</div>
)rml";

IW_SECURITY_PREVIEW::IW_SECURITY_PREVIEW ()
{
}

IW_SECURITY_PREVIEW::~IW_SECURITY_PREVIEW ()
{
}

bool IW_SECURITY_PREVIEW::Initialize (Rml::Element* pContainer)
{
   m_pContainer = pContainer;

   m_pContainer->SetInnerRML (s_sRml);

   return true;
}

} // namespace RUBIDIUM
