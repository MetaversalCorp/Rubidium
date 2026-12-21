// Copyright 2026 Metaversal Corporation. All rights reserved.

#include "inspector/diagnostic/Diagnostic.h"

namespace RUBIDIUM
{

static const char* s_sRml =
R"rml(
<div class="diag-title">Position:</div>
<div class="diag-row"><div class="diag-label">Anchor:</div><div class="diag-value" id="diag-val-anchor">--</div></div>
<div class="diag-row"><div class="diag-label">Latitude:</div><div class="diag-value" id="diag-val-latitude">--</div></div>
<div class="diag-row"><div class="diag-label">Longitude:</div><div class="diag-value" id="diag-val-longitude">--</div></div>
)rml";

static const double RADIANS_TO_DEGREES = 180.0 / 3.14159265358979323846;

IW_DIAGNOSTIC_POSITION::IW_DIAGNOSTIC_POSITION () :
   m_pAnchor    (nullptr),
   m_pLatitude  (nullptr),
   m_pLongitude (nullptr)
{
}

IW_DIAGNOSTIC_POSITION::~IW_DIAGNOSTIC_POSITION ()
{
}

bool IW_DIAGNOSTIC_POSITION::Initialize (Rml::Element* pContainer)
{
   bool bResult = false;

   m_pContainer = pContainer;

   if (m_pContainer)
   {
      m_pContainer->SetInnerRML (s_sRml);

      m_pAnchor    = m_pContainer->GetElementById ("diag-val-anchor");
      m_pLatitude  = m_pContainer->GetElementById ("diag-val-latitude");
      m_pLongitude = m_pContainer->GetElementById ("diag-val-longitude");

      bResult = (m_pAnchor  &&  m_pLatitude  &&  m_pLongitude);
   }

   return bResult;
}

void IW_DIAGNOSTIC_POSITION::Update (const SNEEZE::VIEWPORT::POSITION& Position)
{
   char szBuf[256];

   // Same text as the compositor's ANCHOR log line.
   if (Position.bAnchor)
   {
      std::snprintf (szBuf, sizeof (szBuf),
         "anchored to '%s' (%s/%s, objectIx %llu) | radius %.0f m",
         Position.sAnchor_Name.c_str (),
         Position.sAnchor_Class.c_str (),
         Position.sAnchor_Type.c_str (),
         (unsigned long long) Position.qwAnchor_ObjectIx,
         Position.dRootRadius);
   }
   else
      std::snprintf (szBuf, sizeof (szBuf), "detached (open space / map origin)");

   m_pAnchor->SetInnerRML (UTILS::Escape (szBuf, false));

   if (Position.bLatLon)
   {
      std::snprintf (szBuf, sizeof (szBuf), "%.6f&#176;", Position.dLatitude  * RADIANS_TO_DEGREES);
      m_pLatitude->SetInnerRML (szBuf);

      std::snprintf (szBuf, sizeof (szBuf), "%.6f&#176;", Position.dLongitude * RADIANS_TO_DEGREES);
      m_pLongitude->SetInnerRML (szBuf);
   }
   else
   {
      m_pLatitude ->SetInnerRML ("--");
      m_pLongitude->SetInnerRML ("--");
   }
}

} // namespace RUBIDIUM
