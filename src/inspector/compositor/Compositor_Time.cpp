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

#include "inspector/compositor/Compositor.h"

#include <ctime>

namespace RUBIDIUM
{

static const char* s_sRml =
R"rml(
<div class="detail-section"><span class="section-arrow">&#xE5C5;</span><span class="comp-title">Time</span><div class="comp-copy-section">&#xE14D;</div></div>
<div class="detail-section-body">
<div class="comp-row comp-head"><div class="comp-label"></div><div class="comp-value">Local</div><div class="comp-unit"></div><div class="comp-value">UTC</div><div class="comp-unit"></div><div class="comp-value">MTC</div><div class="comp-unit"></div></div>
<div class="comp-row"><div class="comp-label">Current</div><div class="comp-value" id="comp-val-time-current-local">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-time-current-utc">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-time-current-mtc">--</div><div class="comp-unit"></div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Viewport</div><div class="comp-value" id="comp-val-time-viewport-local">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-time-viewport-utc">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-time-viewport-mtc">--</div><div class="comp-unit"></div><div class="comp-copy">&#xE14D;</div></div>
</div>
)rml";

// The computer's offset from UTC at ut, in minutes east, by the OS's own zone
// rules, so daylight saving follows the date. False where the OS cannot
// convert (before 1970 on Windows).
static bool Zone_Local (int64_t ut, int16_t& nZone)
{
   bool        bResult = false;
   std::time_t tTime   = static_cast<std::time_t> ((ut >= 0) ? ut / 1000 : (ut - 999) / 1000);
   std::tm     tmLocal = { };
   std::tm     tmUtc   = { };

#if defined(_MSC_VER)
   bool bConvert = localtime_s (&tmLocal, &tTime) == 0  &&  gmtime_s (&tmUtc, &tTime) == 0;
#else
   bool bConvert = localtime_r (&tTime, &tmLocal) != nullptr  &&  gmtime_r (&tTime, &tmUtc) != nullptr;
#endif

   if (bConvert)
   {
      int nDay = (tmLocal.tm_year != tmUtc.tm_year) ? ((tmLocal.tm_year > tmUtc.tm_year) ? 1 : -1) : tmLocal.tm_yday - tmUtc.tm_yday;

      nZone   = static_cast<int16_t> (nDay * 1440 + (tmLocal.tm_hour - tmUtc.tm_hour) * 60 + tmLocal.tm_min - tmUtc.tm_min);
      bResult = true;
   }

   return bResult;
}

// "2027-01-01 00:00:00", then ".000" when bMilli and " -08:00" when bZone.
static std::string Civil_Text (int64_t ut, int16_t nZone, bool bZone, bool bMilli)
{
   ECLIPS3::CIVILTIME cvt = ECLIPS3::Cvt_From_Ut (ut, nZone);
   char               szBuf[64];

   std::snprintf (szBuf, sizeof (szBuf), "%04d-%02d-%02d %02d:%02d:%02d", cvt.nYear, cvt.bMonth, cvt.bDay, cvt.bHour, cvt.bMinute, cvt.bSecond);

   std::string sResult = szBuf;

   if (bMilli)
   {
      std::snprintf (szBuf, sizeof (szBuf), ".%03u", static_cast<unsigned> (cvt.dwFraction / 10000));
      sResult += szBuf;
   }

   if (bZone)
   {
      int nMinutes = (nZone < 0) ? -nZone : nZone;

      std::snprintf (szBuf, sizeof (szBuf), " %c%02d:%02d", (nZone < 0) ? '-' : '+', nMinutes / 60, nMinutes % 60);
      sResult += szBuf;
   }

   return sResult;
}

// Text_From_Mt without the hundredths: "25.5.1 00:78:80".
static std::string Mtc_Text (int64_t mt)
{
   std::string            sResult = ECLIPS3::Text_From_Mt (mt);
   std::string::size_type nDot    = sResult.rfind ('.');

   if (nDot != std::string::npos)
      sResult.erase (nDot);

   return sResult;
}

// NT Time, 100 ns since 1601 UTC.
static int64_t Nt_From_Ut (int64_t ut)
{
   int64_t nt = (ut - ECLIPS3::UT_WT_ORIGIN) * 10000;

   return nt;
}

// Exact: Ut_From_Tt rounds to the nearest ms (a half up) and a tick is
// 15.625 ms, so the part of a ms it drops repeats every 8 ticks (125 ms) and
// is added back from tt's place among them.
static int64_t Nt_From_Tt (int64_t tt)
{
   int64_t nTick = ((tt % 8) + 8) % 8;
   int64_t nt    = Nt_From_Ut (ECLIPS3::Ut_From_Tt (tt)) + nTick * 156250 - ((nTick * 1000 + 32) / 64) * 10000;

   return nt;
}

// The local time at ut, with its offset; false where the OS cannot convert.
static bool Local_Text (int64_t ut, bool bMilli, std::string& sText)
{
   int16_t nZone   = 0;
   bool    bResult = Zone_Local (ut, nZone);

   if (bResult)
      sText = Civil_Text (ut, nZone, true, bMilli);

   return bResult;
}

IW_COMPOSITOR_TIME::IW_COMPOSITOR_TIME () :
   m_apCell   { },
   m_aInstant { }
{
}

IW_COMPOSITOR_TIME::~IW_COMPOSITOR_TIME ()
{
}

bool IW_COMPOSITOR_TIME::Initialize (Rml::Element* pContainer)
{
   static const char* const s_asRow[kROW_COUNT]       = { "current", "viewport", };
   static const char* const s_asColumn[kCOLUMN_COUNT] = { "local", "utc", "mtc", };

   bool bResult = false;

   m_pContainer = pContainer;

   if (m_pContainer)
   {
      m_pContainer->SetInnerRML (s_sRml);

      bResult = true;

      for (int nRow = 0; nRow < kROW_COUNT; nRow++)
      {
         for (int nColumn = 0; nColumn < kCOLUMN_COUNT; nColumn++)
         {
            m_apCell[nRow][nColumn] = m_pContainer->GetElementById (std::string ("comp-val-time-") + s_asRow[nRow] + "-" + s_asColumn[nColumn]);
            bResult                 = bResult  &&  m_apCell[nRow][nColumn] != nullptr;
         }
      }
   }

   return bResult;
}

void IW_COMPOSITOR_TIME::Update (const SNEEZE::VIEWPORT* pViewport)
{
   int64_t utNow      = ECLIPS3::Ut_Now ();
   int64_t ttViewport = pViewport->Time ();

   m_aInstant[kROW_CURRENT]  = { utNow,                            ECLIPS3::Tt_From_Ut (utNow), };
   m_aInstant[kROW_VIEWPORT] = { ECLIPS3::Ut_From_Tt (ttViewport), ttViewport,                  };

   for (int nRow = 0; nRow < kROW_COUNT; nRow++)
   {
      const INSTANT& Instant = m_aInstant[nRow];
      std::string    sLocal;

      m_apCell[nRow][kCOLUMN_LOCAL]->SetInnerRML (Local_Text (Instant.ut, false, sLocal) ? sLocal : std::string ("--"));
      m_apCell[nRow][kCOLUMN_UTC]  ->SetInnerRML (Civil_Text (Instant.ut, 0, false, false));
      m_apCell[nRow][kCOLUMN_MTC]  ->SetInnerRML (Mtc_Text (ECLIPS3::Mt_From_Tt (Instant.tt)));
   }
}

std::vector<std::string> IW_COMPOSITOR_TIME::Row (const Rml::Element* pRow) const
{
   std::vector<std::string> asResult;

   for (int nRow = 0; nRow < kROW_COUNT; nRow++)
   {
      if (pRow == m_apCell[nRow][0]->GetParentNode ())
      {
         const INSTANT& Instant = m_aInstant[nRow];
         std::string    sLocal;

         asResult.push_back (Local_Text (Instant.ut, true, sLocal) ? sLocal : std::string ("--"));
         asResult.push_back (Civil_Text (Instant.ut, 0, false, true));
         asResult.push_back (ECLIPS3::Text_From_Mt (ECLIPS3::Mt_From_Tt (Instant.tt)));
      }
   }

   return asResult;
}

nlohmann::ordered_json IW_COMPOSITOR_TIME::Json () const
{
   static const char* const s_asRow[kROW_COUNT] = { "Current", "Viewport", };

   nlohmann::ordered_json jResult = nlohmann::ordered_json::object ();

   for (int nRow = 0; nRow < kROW_COUNT; nRow++)
   {
      const INSTANT&         Instant = m_aInstant[nRow];
      int64_t                mt      = ECLIPS3::Mt_From_Tt (Instant.tt);
      nlohmann::ordered_json jRow    = nlohmann::ordered_json::object ();
      std::string            sLocal;

      if (Local_Text (Instant.ut, true, sLocal))
         jRow["sLocal"] = sLocal;
      else
         jRow["sLocal"] = nullptr;

      jRow["sUtc"] = Civil_Text (Instant.ut, 0, false, true);
      jRow["sMtc"] = ECLIPS3::Text_From_Mt (mt);
      jRow["ut"]   = Instant.ut;
      jRow["wt"]   = (nRow == kROW_CURRENT) ? ECLIPS3::Wt_From_Ut (Instant.ut) : ECLIPS3::Wt_From_Tt (Instant.tt);
      jRow["nt"]   = (nRow == kROW_CURRENT) ? Nt_From_Ut (Instant.ut)          : Nt_From_Tt (Instant.tt);
      jRow["tt"]   = Instant.tt;
      jRow["mt"]   = mt;

      jResult[s_asRow[nRow]] = jRow;
   }

   return jResult;
}

} // namespace RUBIDIUM
