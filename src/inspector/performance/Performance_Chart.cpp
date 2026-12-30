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

#include "inspector/performance/Performance.h"

namespace RUBIDIUM
{

static const char* s_sRml =
R"rml(
<div class="placeholder-icon" style="padding-top: 16dp; font-size: 32dp;">&#xE6C1;</div>
<div class="placeholder" style="padding-top: 4dp; font-size: 11dp;">Timeline chart coming soon</div>
)rml";

IW_PERFORMANCE_CHART::IW_PERFORMANCE_CHART ()
{
}

IW_PERFORMANCE_CHART::~IW_PERFORMANCE_CHART ()
{
}

bool IW_PERFORMANCE_CHART::Initialize (Rml::Element* pContainer)
{
   m_pContainer = pContainer;

   m_pContainer->SetInnerRML (s_sRml);

   return true;
}

} // namespace RUBIDIUM
