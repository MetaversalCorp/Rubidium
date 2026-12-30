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
<div id="perf-log-lines">
   <div class="log-line" style="color: #808689;">Waiting for performance data...</div>
</div>
)rml";

IW_PERFORMANCE_LOG::IW_PERFORMANCE_LOG () :
   m_pLines (nullptr)
{
}

IW_PERFORMANCE_LOG::~IW_PERFORMANCE_LOG ()
{
}

bool IW_PERFORMANCE_LOG::Initialize (Rml::Element* pContainer)
{
   m_pContainer = pContainer;

   m_pContainer->SetInnerRML (s_sRml);

   m_pLines = m_pContainer->GetElementById ("perf-log-lines");

   return (m_pLines != nullptr);
}

void IW_PERFORMANCE_LOG::AppendLine (const char* sLine)
{
   if (!m_pLines)
      return;

   Rml::ElementPtr pOwned = m_pLines->GetOwnerDocument ()->CreateElement ("div");
   Rml::Element* pLine = pOwned.get ();
   pLine->SetClass ("log-line", true);
   pLine->SetInnerRML (sLine);
   m_pLines->AppendChild (std::move (pOwned));
}

void IW_PERFORMANCE_LOG::Clear ()
{
   if (m_pLines)
      m_pLines->SetInnerRML ("");
}

} // namespace RUBIDIUM
