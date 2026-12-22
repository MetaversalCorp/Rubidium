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
   if (m_pContainer)
      m_pContainer->RemoveEventListener (Rml::EventId::Click, this);
}

bool IW_DIAGNOSTIC::Initialize (Rml::Element* pContainer)
{
   bool bResult = false;

   m_pContainer = pContainer;

   if (m_pContainer)
   {
      m_pContainer->SetInnerRML (s_sRml);
      m_pContainer->AddEventListener (Rml::EventId::Click, this);

      bResult = CreateWidgets (s_afnCreateWidget, kWIDGET_COUNT);
   }

   return bResult;
}

// Any row's copy button puts that row's value on the clipboard as plain text.
void IW_DIAGNOSTIC::ProcessEvent (Rml::Event& Event)
{
   Rml::Element* pTarget = Event.GetTargetElement ();
   Rml::Element* pRow    = (pTarget  &&  pTarget->IsClassSet ("diag-copy")) ? pTarget->GetParentNode () : nullptr;

   if (pRow)
   {
      Rml::Element* pValue = nullptr;

      for (int nChild = 0; nChild < pRow->GetNumChildren ()  &&  pValue == nullptr; nChild++)
      {
         if (pRow->GetChild (nChild)->IsClassSet ("diag-value"))
            pValue = pRow->GetChild (nChild);
      }

      if (pValue  &&  Rml::GetSystemInterface ())
         Rml::GetSystemInterface ()->SetClipboardText (Rml::StringUtilities::DecodeRml (pValue->GetInnerRML ()));
   }
}

IW_DIAGNOSTIC_MOVEMENT* IW_DIAGNOSTIC::Movement () const { return static_cast<IW_DIAGNOSTIC_MOVEMENT*> (Widget (kWIDGET_MOVEMENT)); }
IW_DIAGNOSTIC_POSITION* IW_DIAGNOSTIC::Position () const { return static_cast<IW_DIAGNOSTIC_POSITION*> (Widget (kWIDGET_POSITION)); }

// Mirrors CommaGroup in Sneeze's Compositor.cpp (the MOVE log), which is private
// to the engine. MSVC's printf has no grouping flag, so group by hand.
std::string IW_DIAGNOSTIC::CommaGroup (double dValue, int nDecimals)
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

} // namespace RUBIDIUM
