// Copyright 2026 Metaversal Corporation. All rights reserved.

#include "inspector/diagnostic/Diagnostic.h"

namespace RUBIDIUM
{

static const char* s_sRml =
R"rml(
<div class="diag-title">Movement:</div>
<div class="diag-row"><div class="diag-copy">&#xE14D;</div><div class="diag-label">Speed:</div><div class="diag-value" id="diag-val-speed">--</div></div>
<div class="diag-row"><div class="diag-copy">&#xE14D;</div><div class="diag-label">Rootdist:</div><div class="diag-value" id="diag-val-rootdist">--</div></div>
<div class="diag-row"><div class="diag-copy">&#xE14D;</div><div class="diag-label">Scale:</div><div class="diag-value" id="diag-val-movescale">--</div></div>
)rml";

IW_DIAGNOSTIC_MOVEMENT::IW_DIAGNOSTIC_MOVEMENT () :
   m_pSpeed     (nullptr),
   m_pRootDist  (nullptr),
   m_pMoveScale (nullptr)
{
}

IW_DIAGNOSTIC_MOVEMENT::~IW_DIAGNOSTIC_MOVEMENT ()
{
}

bool IW_DIAGNOSTIC_MOVEMENT::Initialize (Rml::Element* pContainer)
{
   bool bResult = false;

   m_pContainer = pContainer;

   if (m_pContainer)
   {
      m_pContainer->SetInnerRML (s_sRml);

      m_pSpeed     = m_pContainer->GetElementById ("diag-val-speed");
      m_pRootDist  = m_pContainer->GetElementById ("diag-val-rootdist");
      m_pMoveScale = m_pContainer->GetElementById ("diag-val-movescale");

      bResult = (m_pSpeed  &&  m_pRootDist  &&  m_pMoveScale);
   }

   return bResult;
}

void IW_DIAGNOSTIC_MOVEMENT::Update (const SNEEZE::VIEWPORT::MOVEMENT& Movement)
{
   m_pSpeed    ->SetInnerRML (IW_DIAGNOSTIC::CommaGroup (Movement.dSpeedMps / 1000.0, 4) + " km/s");
   m_pRootDist ->SetInnerRML (IW_DIAGNOSTIC::CommaGroup (Movement.dRootDist / 1000.0, 4) + " km");
   m_pMoveScale->SetInnerRML (IW_DIAGNOSTIC::CommaGroup (Movement.dMoveScale,         2));
}

} // namespace RUBIDIUM
