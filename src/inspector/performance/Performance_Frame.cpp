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

const char* IW_PERFORMANCE::s_sRml =
R"rml(
<div id="perf-toolbar" class="panel-toolbar"></div>
<div id="perf-metrics" class="perf-metrics"></div>
<div id="perf-chart"   class="perf-chart"></div>
<div id="perf-log"     class="perf-log"></div>
)rml";

const FN_CREATEWIDGET IW_PERFORMANCE::s_afnCreateWidget[kWIDGET_COUNT] =
{
   IW_PERFORMANCE_TOOLBAR::Create,
   IW_PERFORMANCE_METRICS::Create,
   IW_PERFORMANCE_CHART::Create,
   IW_PERFORMANCE_LOG::Create,
};

IW_PERFORMANCE::IW_PERFORMANCE ()
{
}

IW_PERFORMANCE::~IW_PERFORMANCE ()
{
}

bool IW_PERFORMANCE::Initialize (Rml::Element* pContainer)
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

IW_PERFORMANCE_TOOLBAR* IW_PERFORMANCE::Toolbar () const { return static_cast<IW_PERFORMANCE_TOOLBAR*> (Widget (kWIDGET_TOOLBAR)); }
IW_PERFORMANCE_METRICS* IW_PERFORMANCE::Metrics () const { return static_cast<IW_PERFORMANCE_METRICS*> (Widget (kWIDGET_METRICS)); }
IW_PERFORMANCE_CHART*   IW_PERFORMANCE::Chart ()   const { return static_cast<IW_PERFORMANCE_CHART*>   (Widget (kWIDGET_CHART)); }
IW_PERFORMANCE_LOG*     IW_PERFORMANCE::Log ()     const { return static_cast<IW_PERFORMANCE_LOG*>     (Widget (kWIDGET_LOG)); }

} // namespace RUBIDIUM
