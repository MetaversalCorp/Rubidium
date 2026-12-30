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

#include "inspector/network/Network.h"

namespace RUBIDIUM
{

static const char* s_sRml =
R"rml(
<div class="waterfall-header">0 ms</div>
<div class="waterfall-bars"></div>
)rml";

IW_NETWORK_WATERFALL::IW_NETWORK_WATERFALL () :
   m_pHeader (nullptr),
   m_pBars   (nullptr)
{
}

bool IW_NETWORK_WATERFALL::Initialize (Rml::Element* pContainer)
{
   m_pContainer = pContainer;

   m_pContainer->SetInnerRML (s_sRml);

   m_pHeader = m_pContainer->GetChild (0);
   m_pBars   = m_pContainer->GetChild (1);

   return (m_pHeader  &&  m_pBars);
}

IW_NETWORK_WATERFALL::~IW_NETWORK_WATERFALL ()
{
}

} // namespace RUBIDIUM
