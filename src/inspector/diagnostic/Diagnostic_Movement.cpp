// Copyright 2026 Metaversal Corporation. All rights reserved.

#include "inspector/diagnostic/Diagnostic.h"

namespace RUBIDIUM
{

static const char* s_sRml =
R"rml(
<div class="diag-title">Movement:</div>
<div class="diag-row"><div class="diag-label">Speed:</div><div class="diag-value" id="diag-val-speed">--</div></div>
<div class="diag-row"><div class="diag-label">Alt-Surface:</div><div class="diag-value" id="diag-val-altsurface">--</div></div>
<div class="diag-row"><div class="diag-label">Alt-Planet:</div><div class="diag-value" id="diag-val-altplanet">--</div></div>
<div class="diag-row"><div class="diag-label">Rootdist:</div><div class="diag-value" id="diag-val-rootdist">--</div></div>
<div class="diag-row"><div class="diag-label">Scale:</div><div class="diag-value" id="diag-val-movescale">--</div></div>
)rml";

// Mirrors CommaGroup in Sneeze's Compositor.cpp (the MOVE log), which is private
// to the engine. MSVC's printf has no grouping flag, so group by hand.
static std::string CommaGroup (double dValue, int nDecimals)
{
   char szRaw[64];
   std::snprintf (szRaw, sizeof (szRaw), "%.*f", nDecimals, dValue);

   std::string sRaw (szRaw);
   bool        bNeg = (!sRaw.empty ()  &&  sRaw[0] == '-');
   if (bNeg)
      sRaw.erase (sRaw.begin ());

   std::string::size_type nDot  = sRaw.find ('.');
   std::string            sInt  = (nDot == std::string::npos) ? sRaw : sRaw.substr (0, nDot);
   std::string            sFrac = (nDot == std::string::npos) ? ""   : sRaw.substr (nDot);

   std::string sGrouped;
   int         nCount = 0;
   for (std::string::size_type i = sInt.size (); i > 0; --i)
   {
      sGrouped.insert (sGrouped.begin (), sInt[i - 1]);
      if (++nCount % 3 == 0  &&  i > 1)
         sGrouped.insert (sGrouped.begin (), ',');
   }

   std::string sResult = (bNeg ? "-" : "") + sGrouped + sFrac;
   return sResult;
}

IW_DIAGNOSTIC_MOVEMENT::IW_DIAGNOSTIC_MOVEMENT () :
   m_pSpeed      (nullptr),
   m_pAltSurface (nullptr),
   m_pAltPlanet  (nullptr),
   m_pRootDist   (nullptr),
   m_pMoveScale  (nullptr)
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

      m_pSpeed      = m_pContainer->GetElementById ("diag-val-speed");
      m_pAltSurface = m_pContainer->GetElementById ("diag-val-altsurface");
      m_pAltPlanet  = m_pContainer->GetElementById ("diag-val-altplanet");
      m_pRootDist   = m_pContainer->GetElementById ("diag-val-rootdist");
      m_pMoveScale  = m_pContainer->GetElementById ("diag-val-movescale");

      bResult = (m_pSpeed  &&  m_pAltSurface  &&  m_pAltPlanet  &&  m_pRootDist  &&  m_pMoveScale);
   }

   return bResult;
}

void IW_DIAGNOSTIC_MOVEMENT::Update (const SNEEZE::VIEWPORT::MOVEMENT& Movement)
{
   m_pSpeed     ->SetInnerRML (CommaGroup (Movement.dSpeedMps   / 1000.0, 4) + " km/s");
   m_pAltSurface->SetInnerRML (CommaGroup (Movement.dAltSurface / 1000.0, 4) + " km");
   m_pAltPlanet ->SetInnerRML (CommaGroup (Movement.dAltPlanet  / 1000.0, 4) + " km");
   m_pRootDist  ->SetInnerRML (CommaGroup (Movement.dRootDist   / 1000.0, 4) + " km");
   m_pMoveScale ->SetInnerRML (CommaGroup (Movement.dMoveScale,           2));
}

} // namespace RUBIDIUM
