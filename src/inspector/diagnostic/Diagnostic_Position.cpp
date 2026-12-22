// Copyright 2026 Metaversal Corporation. All rights reserved.

#include "inspector/diagnostic/Diagnostic.h"

namespace RUBIDIUM
{

static const char* s_sRml =
R"rml(
<div class="diag-title">Position:</div>
<div class="diag-row"><div class="diag-copy">&#xE14D;</div><div class="diag-label">Anchor:</div><div class="diag-value" id="diag-val-anchor">--</div></div>
<div class="diag-row"><div class="diag-copy">&#xE14D;</div><div class="diag-label">Latitude:</div><div class="diag-value" id="diag-val-latitude">--</div></div>
<div class="diag-row"><div class="diag-copy">&#xE14D;</div><div class="diag-label">Longitude:</div><div class="diag-value" id="diag-val-longitude">--</div></div>
<div class="diag-row"><div class="diag-copy">&#xE14D;</div><div class="diag-label">Altitude:</div><div class="diag-value" id="diag-val-altsurface">--</div></div>
<div class="diag-row"><div class="diag-copy">&#xE14D;</div><div class="diag-label">FPS:</div><div class="diag-value" id="diag-val-fps">--</div></div>
<div class="diag-row"><div class="diag-copy">&#xE14D;</div><div class="diag-label">Camera:</div><div class="diag-value" id="diag-val-camera">--</div></div>
<div class="diag-row"><div class="diag-copy">&#xE14D;</div><div class="diag-label">Camera (body):</div><div class="diag-value" id="diag-val-camera-body">--</div></div>
<div class="diag-row"><div class="diag-copy">&#xE14D;</div><div class="diag-label">Direction:</div><div class="diag-value" id="diag-val-direction">--</div></div>
<div class="diag-row"><div class="diag-copy">&#xE14D;</div><div class="diag-label">Direction (body):</div><div class="diag-value" id="diag-val-direction-body">--</div></div>
)rml";

static const double RADIANS_TO_DEGREES = 180.0 / 3.14159265358979323846;

static std::string FormatKm (double dX, double dY, double dZ)
{
   std::string sResult = IW_DIAGNOSTIC::CommaGroup (dX / 1000.0, 4) + ", " +
                         IW_DIAGNOSTIC::CommaGroup (dY / 1000.0, 4) + ", " +
                         IW_DIAGNOSTIC::CommaGroup (dZ / 1000.0, 4) + " km";
   return sResult;
}

static std::string FormatDirection (double dX, double dY, double dZ)
{
   char szBuf[96];
   std::snprintf (szBuf, sizeof (szBuf), "%.6f, %.6f, %.6f", dX, dY, dZ);

   return std::string (szBuf);
}

IW_DIAGNOSTIC_POSITION::IW_DIAGNOSTIC_POSITION () :
   m_pAnchor         (nullptr),
   m_pLatitude       (nullptr),
   m_pLongitude      (nullptr),
   m_pAltSurface     (nullptr),
   m_pFps            (nullptr),
   m_pCamera         (nullptr),
   m_pCamera_Body    (nullptr),
   m_pDirection      (nullptr),
   m_pDirection_Body (nullptr)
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

      m_pAnchor         = m_pContainer->GetElementById ("diag-val-anchor");
      m_pLatitude       = m_pContainer->GetElementById ("diag-val-latitude");
      m_pLongitude      = m_pContainer->GetElementById ("diag-val-longitude");
      m_pAltSurface     = m_pContainer->GetElementById ("diag-val-altsurface");
      m_pFps            = m_pContainer->GetElementById ("diag-val-fps");
      m_pCamera         = m_pContainer->GetElementById ("diag-val-camera");
      m_pCamera_Body    = m_pContainer->GetElementById ("diag-val-camera-body");
      m_pDirection      = m_pContainer->GetElementById ("diag-val-direction");
      m_pDirection_Body = m_pContainer->GetElementById ("diag-val-direction-body");

      bResult = (m_pAnchor  &&  m_pLatitude  &&  m_pLongitude  &&  m_pAltSurface  &&
                 m_pFps  &&  m_pCamera  &&  m_pCamera_Body  &&  m_pDirection  &&  m_pDirection_Body);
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
         "'%s' (%s/%s, objectIx %llu) | radius %.0f m",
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

   m_pAltSurface->SetInnerRML (IW_DIAGNOSTIC::CommaGroup (Position.dAltSurface / 1000.0, 4) + " km");
   m_pFps       ->SetInnerRML (std::to_string (Position.nFps));
   m_pCamera    ->SetInnerRML (FormatKm        (Position.dp3Eye.dX,     Position.dp3Eye.dY,     Position.dp3Eye.dZ));
   m_pDirection ->SetInnerRML (FormatDirection (Position.dv3Forward.dX, Position.dv3Forward.dY, Position.dv3Forward.dZ));

   if (Position.bLatLon)
   {
      m_pCamera_Body   ->SetInnerRML (FormatKm        (Position.dv3Eye_Body.dX,     Position.dv3Eye_Body.dY,     Position.dv3Eye_Body.dZ));
      m_pDirection_Body->SetInnerRML (FormatDirection (Position.dv3Forward_Body.dX, Position.dv3Forward_Body.dY, Position.dv3Forward_Body.dZ));
   }
   else
   {
      m_pCamera_Body   ->SetInnerRML ("--");
      m_pDirection_Body->SetInnerRML ("--");
   }
}

} // namespace RUBIDIUM
