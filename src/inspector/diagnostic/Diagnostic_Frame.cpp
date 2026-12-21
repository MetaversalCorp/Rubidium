// Copyright 2026 Metaversal Corporation. All rights reserved.

#include "inspector/diagnostic/Diagnostic.h"

namespace RUBIDIUM
{

const char* IW_DIAGNOSTIC::s_sRml =
R"rml(
<div id="diag-movement" class="diag-section"></div>
<div id="diag-position" class="diag-section"></div>
)rml";

const FN_CREATEWIDGET IW_DIAGNOSTIC::s_afnCreateWidget[kWIDGET_COUNT] =
{
   IW_DIAGNOSTIC_MOVEMENT::Create,
   IW_DIAGNOSTIC_POSITION::Create,
};

IW_DIAGNOSTIC::IW_DIAGNOSTIC ()
{
}

IW_DIAGNOSTIC::~IW_DIAGNOSTIC ()
{
}

bool IW_DIAGNOSTIC::Initialize (Rml::Element* pContainer)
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

IW_DIAGNOSTIC_MOVEMENT* IW_DIAGNOSTIC::Movement () const { return static_cast<IW_DIAGNOSTIC_MOVEMENT*> (Widget (kWIDGET_MOVEMENT)); }
IW_DIAGNOSTIC_POSITION* IW_DIAGNOSTIC::Position () const { return static_cast<IW_DIAGNOSTIC_POSITION*> (Widget (kWIDGET_POSITION)); }

} // namespace RUBIDIUM
