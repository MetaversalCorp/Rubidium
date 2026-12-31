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

// This section belongs in the Performance tab; move it there when that tab is
// built.

#include "inspector/compositor/Compositor.h"

namespace RUBIDIUM
{

static const char* s_sRml =
R"rml(
<div class="detail-section"><span class="section-arrow">&#xE5C5;</span><span class="comp-title">Rendering</span><div class="comp-copy-section">&#xE14D;</div></div>
<div class="detail-section-body">
<div class="comp-row comp-head"><div class="comp-label"></div><div class="comp-value">Now</div><div class="comp-unit"></div><div class="comp-value">10 s average</div><div class="comp-unit"></div></div>
<div class="comp-row"><div class="comp-label">Display rate</div><div class="comp-value" id="comp-val-render-display-last">--</div><div class="comp-unit">Hz</div><div class="comp-value" id="comp-val-render-display-trend">--</div><div class="comp-unit">Hz</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Compositor rate</div><div class="comp-value" id="comp-val-render-compositor-last">--</div><div class="comp-unit">Hz</div><div class="comp-value" id="comp-val-render-compositor-trend">--</div><div class="comp-unit">Hz</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Frame size</div><div class="comp-value" id="comp-val-render-size-last">--</div><div class="comp-unit">px</div><div class="comp-value" id="comp-val-render-size-trend">--</div><div class="comp-unit">px</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Spheres</div><div class="comp-value" id="comp-val-render-spheres-last">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-render-spheres-trend">--</div><div class="comp-unit"></div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Curves</div><div class="comp-value" id="comp-val-render-curves-last">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-render-curves-trend">--</div><div class="comp-unit"></div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Meshes</div><div class="comp-value" id="comp-val-render-meshes-last">--</div><div class="comp-unit"></div><div class="comp-value" id="comp-val-render-meshes-trend">--</div><div class="comp-unit"></div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Frame time</div><div class="comp-value" id="comp-val-render-tick-last">--</div><div class="comp-unit">ms</div><div class="comp-value" id="comp-val-render-tick-trend">--</div><div class="comp-unit">ms</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Input</div><div class="comp-value" id="comp-val-render-input-last">--</div><div class="comp-unit">ms</div><div class="comp-value" id="comp-val-render-input-trend">--</div><div class="comp-unit">ms</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Scene</div><div class="comp-value" id="comp-val-render-scene-last">--</div><div class="comp-unit">ms</div><div class="comp-value" id="comp-val-render-scene-trend">--</div><div class="comp-unit">ms</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Submit</div><div class="comp-value" id="comp-val-render-submit-last">--</div><div class="comp-unit">ms</div><div class="comp-value" id="comp-val-render-submit-trend">--</div><div class="comp-unit">ms</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Render</div><div class="comp-value" id="comp-val-render-render-last">--</div><div class="comp-unit">ms</div><div class="comp-value" id="comp-val-render-render-trend">--</div><div class="comp-unit">ms</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">GPU</div><div class="comp-value" id="comp-val-render-gpu-last">--</div><div class="comp-unit">ms</div><div class="comp-value" id="comp-val-render-gpu-trend">--</div><div class="comp-unit">ms</div><div class="comp-copy">&#xE14D;</div></div>
<div class="comp-row"><div class="comp-label">Publish</div><div class="comp-value" id="comp-val-render-publish-last">--</div><div class="comp-unit">ms</div><div class="comp-value" id="comp-val-render-publish-trend">--</div><div class="comp-unit">ms</div><div class="comp-copy">&#xE14D;</div></div>
</div>
)rml";

// A cell's id is "comp-val-render-<value>-<window>".
static const char* const s_asValue[IW_COMPOSITOR_RENDERING::kVALUE_COUNT]   = { "display", "compositor", "size", "spheres", "curves", "meshes", "tick", "input", "scene", "submit", "render", "gpu", "publish", };
static const char* const s_asWindow[IW_COMPOSITOR_RENDERING::kWINDOW_COUNT] = { "last", "trend", };

// The decimals each row shows in each window; the last frame's counts are whole.
static const int s_anDecimal[IW_COMPOSITOR_RENDERING::kVALUE_COUNT][IW_COMPOSITOR_RENDERING::kWINDOW_COUNT] =
{
   { 1, 1, },
   { 1, 1, },
   { 0, 0, },
   { 0, 1, },
   { 0, 1, },
   { 0, 1, },
   { 2, 2, },
   { 2, 2, },
   { 2, 2, },
   { 2, 2, },
   { 2, 2, },
   { 2, 2, },
   { 2, 2, },
};

// "2123 x 1497", without digit grouping.
static std::string Size_Text (double dWidth, double dHeight)
{
   char szBuf[64];

   std::snprintf (szBuf, sizeof (szBuf), "%.0f &#215; %.0f", dWidth, dHeight);

   return szBuf;
}

// The value row nValue shows; the frame size row shows two and reads 0 here.
static double Window_Value (const SNEEZE::VIEWPORT::RENDERING_WINDOW& Window, int nValue)
{
   double dResult = 0.0;

   switch (nValue)
   {
   case IW_COMPOSITOR_RENDERING::kVALUE_DISPLAY:    dResult = Window.dDisplayHz;    break;
   case IW_COMPOSITOR_RENDERING::kVALUE_COMPOSITOR: dResult = Window.dCompositorHz; break;
   case IW_COMPOSITOR_RENDERING::kVALUE_SPHERE:     dResult = Window.dSphere;       break;
   case IW_COMPOSITOR_RENDERING::kVALUE_CURVE:      dResult = Window.dCurve;        break;
   case IW_COMPOSITOR_RENDERING::kVALUE_MESH:       dResult = Window.dMesh;         break;
   case IW_COMPOSITOR_RENDERING::kVALUE_TICK:       dResult = Window.dTick;         break;
   case IW_COMPOSITOR_RENDERING::kVALUE_INPUT:      dResult = Window.dInput;        break;
   case IW_COMPOSITOR_RENDERING::kVALUE_SCENE:      dResult = Window.dScene;        break;
   case IW_COMPOSITOR_RENDERING::kVALUE_SUBMIT:     dResult = Window.dSubmit;       break;
   case IW_COMPOSITOR_RENDERING::kVALUE_RENDER:     dResult = Window.dRender;       break;
   case IW_COMPOSITOR_RENDERING::kVALUE_GPU:        dResult = Window.dGpu;          break;
   case IW_COMPOSITOR_RENDERING::kVALUE_PUBLISH:    dResult = Window.dPublish;      break;
   default:                                                                         break;
   }

   return dResult;
}

IW_COMPOSITOR_RENDERING::IW_COMPOSITOR_RENDERING () :
   m_apValue   { },
   m_Rendering { }
{
}

IW_COMPOSITOR_RENDERING::~IW_COMPOSITOR_RENDERING ()
{
}

bool IW_COMPOSITOR_RENDERING::Initialize (Rml::Element* pContainer)
{
   bool bResult = false;

   m_pContainer = pContainer;

   if (m_pContainer)
   {
      m_pContainer->SetInnerRML (s_sRml);

      bResult = true;

      for (int nValue = 0; nValue < kVALUE_COUNT; nValue++)
      {
         for (int nWindow = 0; nWindow < kWINDOW_COUNT; nWindow++)
         {
            m_apValue[nValue][nWindow] = m_pContainer->GetElementById (std::string ("comp-val-render-") + s_asValue[nValue] + "-" + s_asWindow[nWindow]);
            bResult                    = bResult  &&  m_apValue[nValue][nWindow] != nullptr;
         }
      }
   }

   return bResult;
}

const SNEEZE::VIEWPORT::RENDERING_WINDOW& IW_COMPOSITOR_RENDERING::Window (int nWindow) const
{
   return (nWindow == kWINDOW_LAST) ? m_Rendering.Window_Last : m_Rendering.Window_Trend;
}

void IW_COMPOSITOR_RENDERING::Update (const SNEEZE::VIEWPORT::RENDERING& Rendering)
{
   m_Rendering = Rendering;

   for (int nWindow = 0; nWindow < kWINDOW_COUNT; nWindow++)
   {
      const SNEEZE::VIEWPORT::RENDERING_WINDOW& Window_Shown = Window (nWindow);

      for (int nValue = 0; nValue < kVALUE_COUNT; nValue++)
      {
         if (nValue == kVALUE_SIZE)
            m_apValue[nValue][nWindow]->SetInnerRML (Size_Text (Window_Shown.dWidth, Window_Shown.dHeight));
         else
            m_apValue[nValue][nWindow]->SetInnerRML (IW_COMPOSITOR::CommaGroup (Window_Value (Window_Shown, nValue), s_anDecimal[nValue][nWindow]));
      }
   }
}

std::vector<std::string> IW_COMPOSITOR_RENDERING::Row (const Rml::Element* pRow) const
{
   std::vector<std::string> asResult;

   for (int nValue = 0; nValue < kVALUE_COUNT; nValue++)
   {
      if (pRow == m_apValue[nValue][0]->GetParentNode ())
      {
         for (int nWindow = 0; nWindow < kWINDOW_COUNT; nWindow++)
         {
            const SNEEZE::VIEWPORT::RENDERING_WINDOW& Window_Shown = Window (nWindow);

            if (nValue == kVALUE_SIZE)
               asResult.push_back (IW_COMPOSITOR::Exact (Window_Shown.dWidth) + " \xC3\x97 " + IW_COMPOSITOR::Exact (Window_Shown.dHeight));
            else
               asResult.push_back (IW_COMPOSITOR::Exact (Window_Value (Window_Shown, nValue)));
         }
      }
   }

   return asResult;
}

// Grouped by column. Rates in Hz, sizes in px, times in ms.
nlohmann::ordered_json IW_COMPOSITOR_RENDERING::Json () const
{
   static const char* const s_asColumn[kWINDOW_COUNT] = { "Now", "Average_10s", };

   nlohmann::ordered_json jResult = nlohmann::ordered_json::object ();

   for (int nWindow = 0; nWindow < kWINDOW_COUNT; nWindow++)
   {
      const SNEEZE::VIEWPORT::RENDERING_WINDOW& Window_Shown = Window (nWindow);
      nlohmann::ordered_json                    jColumn      = nlohmann::ordered_json::object ();

      jColumn["dRate_Display"]    = Window_Shown.dDisplayHz;
      jColumn["dRate_Compositor"] = Window_Shown.dCompositorHz;
      jColumn["dWidth"]           = Window_Shown.dWidth;
      jColumn["dHeight"]          = Window_Shown.dHeight;
      jColumn["dSphere"]          = Window_Shown.dSphere;
      jColumn["dCurve"]           = Window_Shown.dCurve;
      jColumn["dMesh"]            = Window_Shown.dMesh;
      jColumn["dTime_Frame"]      = Window_Shown.dTick;
      jColumn["dTime_Input"]      = Window_Shown.dInput;
      jColumn["dTime_Scene"]      = Window_Shown.dScene;
      jColumn["dTime_Submit"]     = Window_Shown.dSubmit;
      jColumn["dTime_Render"]     = Window_Shown.dRender;
      jColumn["dTime_Gpu"]        = Window_Shown.dGpu;
      jColumn["dTime_Publish"]    = Window_Shown.dPublish;

      jResult[s_asColumn[nWindow]] = jColumn;
   }

   return jResult;
}

} // namespace RUBIDIUM
