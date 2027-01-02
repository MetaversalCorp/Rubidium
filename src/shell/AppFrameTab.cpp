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

#include "AppFrameTab.h"
#include "Brand.h"

#include <Image.h>

using namespace RUBIDIUM;

/*******************************************************************************************************************************
**                                                      Class: VIEWPORT_HOST                                                  **
***************************************************************************************************************************** */

class CONTEXT_HOST : public SNEEZE::ICONTEXT
{
public:
   CONTEXT_HOST (RUBIDIUM::INSPECTOR_RML** ppInspectorRml, TABHUD* pTabHud, HWND hWndParent) :
      m_ppInspectorRml (ppInspectorRml),
      m_pTabHud        (pTabHud),
      m_hWndParent     (hWndParent)
   {
   }

   void OnPrimaryOpened (SNEEZE::FABRIC* pFabric, const std::string& sUrl, SNEEZE::USER_DEFAULT& User) override
   {
      m_pTabHud->Primary_Opened (pFabric, sUrl, User);
   }

   void OnNetworkCacheCreated (SNEEZE::CACHE* pCache) override
   {
      if (*m_ppInspectorRml)
         (*m_ppInspectorRml)->OnNetworkCacheCreated (pCache);
   }

   void OnNetworkCacheDeleted (SNEEZE::CACHE* pCache) override
   {
      if (*m_ppInspectorRml)
         (*m_ppInspectorRml)->OnNetworkCacheDeleted (pCache);
   }

   bool OnNetworkFileCreated (SNEEZE::FILE* pNotification) override
   {
      bool bResult = false;

      if (*m_ppInspectorRml)
      {
         bResult = (*m_ppInspectorRml)->OnNetworkFileCreated (pNotification);
         PostMessage (m_hWndParent, WM_NULL, 0, 0);
      }

      return bResult;
   }

   void OnNetworkFileChanged (SNEEZE::FILE* pNotification) override
   {
      if (*m_ppInspectorRml)
      {
         (*m_ppInspectorRml)->OnNetworkFileChanged (pNotification);
         PostMessage (m_hWndParent, WM_NULL, 0, 0);
      }
   }

   void OnNetworkFileDeleted (SNEEZE::FILE* pNotification) override
   {
      if (*m_ppInspectorRml)
      {
         (*m_ppInspectorRml)->OnNetworkFileDeleted (pNotification);
         PostMessage (m_hWndParent, WM_NULL, 0, 0);
      }
   }

   void OnConsoleEntryCreated (std::shared_ptr<const SNEEZE::ENTRY> pEntryPtr) override
   {
      if (*m_ppInspectorRml)
      {
         (*m_ppInspectorRml)->OnConsoleEntryCreated (pEntryPtr);
         PostMessage (m_hWndParent, WM_NULL, 0, 0);
      }
   }

   void OnConsoleEntryDeleted (std::shared_ptr<const SNEEZE::ENTRY> pEntryPtr) override
   {
      if (*m_ppInspectorRml)
      {
         (*m_ppInspectorRml)->OnConsoleEntryDeleted (pEntryPtr);
         PostMessage (m_hWndParent, WM_NULL, 0, 0);
      }
   }

   void OnStorageSiloCreated (SNEEZE::SILO* pSilo) override
   {
      if (*m_ppInspectorRml)
      {
         (*m_ppInspectorRml)->OnStorageSiloCreated (pSilo);
         PostMessage (m_hWndParent, WM_NULL, 0, 0);
      }
   }

   void OnStorageSiloDeleted (SNEEZE::SILO* pSilo) override
   {
      if (*m_ppInspectorRml)
      {
         (*m_ppInspectorRml)->OnStorageSiloDeleted (pSilo);
         PostMessage (m_hWndParent, WM_NULL, 0, 0);
      }
   }

   void OnStorageUnitCreated (SNEEZE::SILO* pSilo, SNEEZE::eSILO_SCOPE eScope) override
   {
      if (*m_ppInspectorRml)
      {
         (*m_ppInspectorRml)->OnStorageUnitChanged (pSilo, eScope);
         PostMessage (m_hWndParent, WM_NULL, 0, 0);
      }
   }

   void OnStorageUnitChanged (SNEEZE::SILO* pSilo, SNEEZE::eSILO_SCOPE eScope, const std::string&) override
   {
      if (*m_ppInspectorRml)
      {
         (*m_ppInspectorRml)->OnStorageUnitChanged (pSilo, eScope);
         PostMessage (m_hWndParent, WM_NULL, 0, 0);
      }
   }

   void OnStorageUnitDeleted (SNEEZE::SILO* pSilo, SNEEZE::eSILO_SCOPE eScope) override
   {
      if (*m_ppInspectorRml)
      {
         (*m_ppInspectorRml)->OnStorageUnitChanged (pSilo, eScope);
         PostMessage (m_hWndParent, WM_NULL, 0, 0);
      }
   }

private:
   INSPECTOR_RML**   m_ppInspectorRml;
   TABHUD*           m_pTabHud;
   HWND              m_hWndParent;
};

class VIEWPORT_HOST : public SNEEZE::IVIEWPORT
{
public:
   VIEWPORT_HOST (RUBIDIUM::CANVAS* pCanvas) :
      m_pCanvas (pCanvas)
   {
   }

   void* FrameWindow () override
   {
      return m_pCanvas->NativeWindowHandle ();
   }

   bool FrameSize (int& nWidth, int& nHeight) override
   {
      return m_pCanvas->FrameSize (nWidth, nHeight);
   }

   void OnFrameReady (const uint32_t* pFB, int nFbW, int nFbH) override
   {
      m_pCanvas->Present (pFB, nFbW, nFbH);
   }

private:
   CANVAS*           m_pCanvas;
};

/*******************************************************************************************************************************
**                                                      Class: APPFRAME_NATIVE                                                **
***************************************************************************************************************************** */

APPFRAMETAB_NATIVE::APPFRAMETAB_NATIVE (HINSTANCE hInst, LOGGER* pLogger, SNEEZE::ENGINE* pSneeze) :
   m_hInst   (hInst),
   m_pLogger (pLogger),
   m_hWndParent (nullptr),
   m_pSneeze (pSneeze),
   m_pInspectorRml (nullptr),
   m_pContext (nullptr),
   m_pViewport (nullptr),
   m_pCtxHost (nullptr),
   m_pVPHost (nullptr),
   m_pTabHud (nullptr),
   m_pDesktop (nullptr),
   m_pCanvas (new CANVAS_NATIVE (pLogger)),
   m_nCanvasPosY (0),
   m_eSession (SNEEZE::CONTEXT::kSESSION_PERSISTENT),
   m_bActive (false),
   m_wcHigh (0),
   m_hIcon (NULL),
   m_nIconSize (0),
   m_nIconSize_Across (0)
{
}

APPFRAMETAB_NATIVE::~APPFRAMETAB_NATIVE ()
{
   Icon_Clear ();
   DestroyContext ();

   if (m_pInspectorRml)
   {
      delete m_pInspectorRml;
      m_pInspectorRml = nullptr;
   }

   // It draws in the canvas's window, and holds the HUD.
   delete m_pDesktop;

   delete m_pCanvas;
   m_pCanvas = nullptr;

   delete m_pTabHud;
   delete m_pVPHost;
   delete m_pCtxHost;
}

bool APPFRAMETAB_NATIVE::Init (HWND hwndParent, int nX, int nY, int nWidth, int nHeight, SNEEZE::CONTEXT::eSESSION eSession, const std::string& sUrl)
{
   bool bResult = false;

   m_hWndParent  = hwndParent;
   m_nCanvasPosY = nY;

   if (m_pCanvas->Initialize (hwndParent, nWidth, nHeight))
   {
      NotifyChildReady (hwndParent);

      m_pInspectorRml = new INSPECTOR_RML ();
      if (!m_pInspectorRml->Initialize ())
      {
         m_pLogger->Log (LOGGER::kLOGLEVEL_Warning, "Tab", "RmlUi Inspector failed to initialize");
         delete m_pInspectorRml;
         m_pInspectorRml = nullptr;
      }
      else
      {
         // The inspector's glb Preview tab opens its own preview context/viewport.
         m_pInspectorRml->SetEngine (m_pSneeze);
      }

      m_pTabHud  = new TABHUD (this, m_pSneeze);
      m_pCtxHost = new CONTEXT_HOST (&m_pInspectorRml, m_pTabHud, hwndParent);
      m_pVPHost  = new VIEWPORT_HOST (m_pCanvas);
      m_pDesktop = new SNEEZE::DESKTOP (m_pSneeze);

      m_sUrl      = sUrl.empty () ? APPNATIVE::GetInstance ()->Storage_Get (SNEEZE::kSILO_SCOPE_PERMANENT_USER, "homepage", PRODUCT_HOME_URL).get<std::string> () : sUrl;
      m_eSession  = eSession;

      APPNATIVE::GetInstance ()->UrlHistory_Add (m_sUrl, m_eSession);

      CreateContext ();
   }

   return bResult;
}

bool APPFRAMETAB_NATIVE::CreateContext (bool bReset)
{
   bool bResult = false;

   m_pTabHud->Context_Opening (m_sUrl, m_eSession);

   if ((m_pContext = m_pSneeze->Context_Open (m_pCtxHost, m_sUrl, m_eSession, bReset)) != nullptr)
   {
      m_pViewport = m_pContext->Viewport ();
      m_pTabHud->Context_Opened (m_pContext);

      m_pViewport->Hud          (m_pTabHud->Hud ());
      m_pViewport->Desktop      (m_pDesktop);
      m_pViewport->DisplayScale (m_pCanvas->DisplayScale ());

      struct ENUM_PURGE : SNEEZE::IENUM_FILE
      {
         void OnAsset (SNEEZE::FILE* pFile) override
         {
            if (pFile->ContentType () == "application/jose+msf")
               pFile->Reset ();
         }
      };
      ENUM_PURGE pEnum_Purge;
      ///      m_pContext->Network ()->File_Enum (&pEnum_Purge);              /// This deadlocks

      if (m_pInspectorRml)
      {
         m_pInspectorRml->SetContext (m_pContext);
         m_pInspectorRml->SetScene   (m_pContext->Scene ());
      }

      bResult = true;
   }
   else
   {
      m_pDesktop->Release ();

      delete m_pCanvas;
      m_pCanvas = nullptr;
   }

   return bResult;
}

// The desktop keeps the renderer, and the window its picture, for the context
// that comes next.
void APPFRAMETAB_NATIVE::DestroyContext ()
{
   if (m_bActive)
   {
      m_bActive = false;
      m_pViewport->Deactivate ();
   }

   if (m_pContext)
   {
      m_pTabHud->Context_Closing ();
      m_pSneeze->Context_Close (m_pContext);
      m_pContext = nullptr;
      m_pViewport = nullptr;
      m_pTabHud->Context_Closed ();
   }
}

std::wstring APPFRAMETAB_NATIVE::Title () const
{
   const std::string& sName = m_pTabHud->Name ();
   int                nSize = MultiByteToWideChar (CP_UTF8, 0, sName.c_str (), static_cast<int> (sName.size ()), nullptr, 0);
   std::wstring       wsTitle (nSize, L'\0');

   MultiByteToWideChar (CP_UTF8, 0, sName.c_str (), static_cast<int> (sName.size ()), wsTitle.data (), nSize);

   return wsTitle;
}

TABHUD* APPFRAMETAB_NATIVE::TabHud () const
{
   return m_pTabHud;
}

void APPFRAMETAB_NATIVE::Icon_Clear ()
{
   if (m_hIcon)
      DestroyIcon (m_hIcon);

   m_hIcon     = NULL;
   m_nIconSize = 0;
}

// Each pixel of the icon is the average of those it covers, weighted by how
// opaque they are, so a large icon stays smooth at this size.
HICON APPFRAMETAB_NATIVE::Icon (int nSize, int& nSize_Across)
{
   if (m_nIconSize != nSize)
   {
      Icon_Clear ();
      m_nIconSize        = nSize;
      m_nIconSize_Across = nSize;

      bool                 bLogo = !m_pTabHud->Logo ().empty ();
      std::ifstream        file (std::filesystem::u8path (bLogo ? m_pTabHud->Logo () : m_pTabHud->Image ()), std::ios::binary);
      std::vector<uint8_t> aFile ((std::istreambuf_iterator<char> (file)), std::istreambuf_iterator<char> ());
      std::vector<uint8_t> aPixel;
      int                  nWidth  = 0;
      int                  nHeight = 0;

      if (!aFile.empty ()  &&  SNEEZE::IMAGE::Decode (aFile, nWidth, nHeight, aPixel)  &&  nWidth > 0  &&  nHeight > 0)
      {
         BITMAPINFO Info  = {};
         void*      pBits = nullptr;

         if (bLogo)
            m_nIconSize_Across = (std::max) (1, nSize * nWidth / nHeight);

         Info.bmiHeader.biSize        = sizeof (Info.bmiHeader);
         Info.bmiHeader.biWidth       = m_nIconSize_Across;
         Info.bmiHeader.biHeight      = -nSize;
         Info.bmiHeader.biPlanes      = 1;
         Info.bmiHeader.biBitCount    = 32;
         Info.bmiHeader.biCompression = BI_RGB;

         HBITMAP hbmColor = CreateDIBSection (NULL, &Info, DIB_RGB_COLORS, &pBits, NULL, 0);
         HBITMAP hbmMask  = CreateBitmap (m_nIconSize_Across, nSize, 1, 1, NULL);

         if (hbmColor  &&  hbmMask)
         {
            uint8_t* pOut = static_cast<uint8_t*> (pBits);

            for (int nY = 0; nY < nSize; nY++)
            {
               int nY0 = nY * nHeight / nSize;
               int nY1 = (std::max) (nY0 + 1, (nY + 1) * nHeight / nSize);

               for (int nX = 0; nX < m_nIconSize_Across; nX++, pOut += 4)
               {
                  int      nX0  = nX * nWidth / m_nIconSize_Across;
                  int      nX1  = (std::max) (nX0 + 1, (nX + 1) * nWidth / m_nIconSize_Across);
                  uint64_t anSum[4] = {};

                  for (int y = nY0; y < nY1; y++)
                  {
                     for (int x = nX0; x < nX1; x++)
                     {
                        const uint8_t* pIn = &aPixel[(static_cast<size_t> (y) * nWidth + x) * 4];

                        for (int c = 0; c < 3; c++)
                           anSum[c] += static_cast<uint64_t> (pIn[c]) * pIn[3];

                        anSum[3] += pIn[3];
                     }
                  }

                  if (anSum[3] > 0)
                  {
                     pOut[0] = static_cast<uint8_t> (anSum[2] / anSum[3]);
                     pOut[1] = static_cast<uint8_t> (anSum[1] / anSum[3]);
                     pOut[2] = static_cast<uint8_t> (anSum[0] / anSum[3]);
                     pOut[3] = static_cast<uint8_t> (anSum[3] / (static_cast<uint64_t> (nY1 - nY0) * (nX1 - nX0)));
                  }
               }
            }

            ICONINFO IconInfo = { TRUE, 0, 0, hbmMask, hbmColor };

            m_hIcon = CreateIconIndirect (&IconInfo);
         }

         if (hbmColor)
            DeleteObject (hbmColor);
         if (hbmMask)
            DeleteObject (hbmMask);
      }
   }

   nSize_Across = m_nIconSize_Across;

   return m_hIcon;
}

SNEEZE::VIEWPORT* APPFRAMETAB_NATIVE::Viewport () const
{
   return m_pViewport;
}

void APPFRAMETAB_NATIVE::NotifyChildReady (HWND hwndParent, bool bRaiseToTop)
{
   HWND hSdlChild = (HWND)m_pCanvas->NativeWindowHandle ();
   if (hSdlChild)
   {
      RECT rcClient;
      GetClientRect (hwndParent, &rcClient);

      int nWidth  =  rcClient.right  - rcClient.left;
      int nHeight = (rcClient.bottom - rcClient.top) - m_nCanvasPosY;

      SetWindowPos (hSdlChild, bRaiseToTop ? HWND_TOP : nullptr, 0, m_nCanvasPosY, nWidth, nHeight, SWP_NOACTIVATE | SWP_NOSIZE);
      m_pCanvas->Resize (nWidth, nHeight);
   }
}

void APPFRAMETAB_NATIVE::Resize (HWND hwndParent)
{
   HWND hSdlChild = (HWND)m_pCanvas->NativeWindowHandle ();
   if (hSdlChild)
   {
      RECT rcClient;
      GetClientRect (hwndParent, &rcClient);

      int nWidth  =  rcClient.right  - rcClient.left;
      int nHeight = (rcClient.bottom - rcClient.top) - m_nCanvasPosY;

      SetWindowPos (hSdlChild, nullptr, 0, m_nCanvasPosY, nWidth, nHeight, SWP_NOACTIVATE | SWP_NOSIZE);
      m_pCanvas->Resize (nWidth, nHeight);
   }
}

void APPFRAMETAB_NATIVE::ProcessInput ()
{
   m_pCanvas->ProcessInput (m_pViewport);

   if (m_pInspectorRml)
      m_pInspectorRml->ProcessPendingFiles ();
}

void APPFRAMETAB_NATIVE::Tick ()
{
   m_pTabHud->Tick ();
}

// Any message brings the frame's loop around.
void APPFRAMETAB_NATIVE::TabHud_Wake ()
{
   PostMessage (m_hWndParent, WM_NULL, 0, 0);
}

void APPFRAMETAB_NATIVE::TabHud_Go (const std::string& sUrl)
{
   Url (sUrl);
}

void APPFRAMETAB_NATIVE::TabHud_Reload ()
{
   Reload (false);
}

bool APPFRAMETAB_NATIVE::Typing (HWND hwndParent, UINT uMessage, WPARAM wParam)
{
   bool              bResult = false;
   bool              bPaste  = false;
   SNEEZE::KEYSTROKE Keystroke;

   if (m_pViewport  &&  m_pCanvas)
   {
      if (uMessage == WM_KEYDOWN)
      {
         bool bAlt = (GetKeyState (VK_MENU) & 0x8000) != 0;

         Keystroke.bShift = (GetKeyState (VK_SHIFT)   & 0x8000) != 0;
         Keystroke.bCtrl  = (GetKeyState (VK_CONTROL) & 0x8000) != 0  &&  !bAlt;

         switch (wParam)
         {
            case VK_LEFT:    Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_LEFT;       break;
            case VK_RIGHT:   Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_RIGHT;      break;
            case VK_UP:      Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_UP;         break;
            case VK_DOWN:    Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_DOWN;       break;
            case VK_HOME:    Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_HOME;       break;
            case VK_END:     Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_END;        break;
            case VK_PRIOR:   Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_PAGEUP;     break;
            case VK_NEXT:    Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_PAGEDOWN;   break;
            case VK_BACK:    Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_BACK;       break;
            case VK_RETURN:  Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_RETURN;     break;
            case VK_TAB:     Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_TAB;        break;
            case VK_ESCAPE:  Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_ESCAPE;     break;

            case 'A':        if (Keystroke.bCtrl)  Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_A;   break;
            case 'C':        if (Keystroke.bCtrl)  Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_C;   break;
            case 'X':        if (Keystroke.bCtrl)  Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_X;   break;
            case 'V':        bPaste = Keystroke.bCtrl;                                           break;

            case VK_DELETE:
               Keystroke.eKey  = Keystroke.bShift ? SNEEZE::KEYSTROKE::kKEY_X : SNEEZE::KEYSTROKE::kKEY_DELETE;
               Keystroke.bCtrl = Keystroke.bCtrl  ||  Keystroke.bShift;
               break;

            case VK_INSERT:
               bPaste = Keystroke.bShift;

               if (Keystroke.bCtrl)
                  Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_C;
               break;
         }

         if (bPaste)
            bResult = m_pCanvas->Paste (m_pViewport);
         else if (Keystroke.eKey != SNEEZE::KEYSTROKE::kKEY_NONE)
            bResult = m_pCanvas->Type (m_pViewport, Keystroke);
      }
      else if (uMessage == WM_CHAR)
      {
         wchar_t      wc = static_cast<wchar_t> (wParam);
         std::wstring wsText;

         if (IS_HIGH_SURROGATE (wc))
            m_wcHigh = wc;
         else
         {
            if (IS_LOW_SURROGATE (wc))
            {
               if (m_wcHigh)
                  wsText = { m_wcHigh, wc };
            }
            else if (wc >= L' '  &&  wc != 0x7F)
               wsText = wc;

            m_wcHigh = 0;
         }

         if (!wsText.empty ())
         {
            char szText[8] = {};

            WideCharToMultiByte (CP_UTF8, 0, wsText.c_str (), static_cast<int> (wsText.size ()), szText, sizeof (szText) - 1, nullptr, nullptr);

            Keystroke.sText = szText;
            bResult = m_pCanvas->Type (m_pViewport, Keystroke);
         }
      }
      else if (uMessage == WM_IME_STARTCOMPOSITION)
      {
         // Only the place is ours: the input method draws its own window, and
         // sends what was chosen as characters.
         SNEEZE::FIELD Field = m_pViewport->Field ();
         HIMC          hImc  = Field.bFocus ? ImmGetContext (hwndParent) : nullptr;

         if (hImc)
         {
            COMPOSITIONFORM Form = {};

            Form.dwStyle      = CFS_POINT;
            Form.ptCurrentPos = { Field.nX, Field.nY + Field.nHeight + m_nCanvasPosY };

            ImmSetCompositionWindow (hImc, &Form);
            ImmReleaseContext (hwndParent, hImc);
         }
      }
   }

   return bResult;
}

void APPFRAMETAB_NATIVE::Show (bool bShow)
{
   m_pCanvas->SetVisible (bShow);
}

void APPFRAMETAB_NATIVE::ViewportAttach ()
{
   m_bActive = true;
   m_pViewport->Activate (m_pVPHost);
}

void APPFRAMETAB_NATIVE::ViewportDetach ()
{
   m_bActive = false;
   m_pViewport->Deactivate ();
   m_pDesktop->Release ();
}

void APPFRAMETAB_NATIVE::ToggleInspector ()
{
   if (m_pInspectorRml)
      m_pInspectorRml->Toggle ();
}

void APPFRAMETAB_NATIVE::Url (const std::string& sUrl)
{
   bool bActive = m_bActive;

   m_sUrl = sUrl;

   DestroyContext ();

   m_pInspectorRml->Reset ();

   if (CreateContext ())
   {
      if (bActive)
         ViewportAttach ();
   }
}

void APPFRAMETAB_NATIVE::Reload (bool bReset)
{
   bool bActive = m_bActive;

   DestroyContext ();

   m_pInspectorRml->Reset ();

   if (CreateContext (bReset))
   {
      if (bActive)
         ViewportAttach ();

      // The renderer comes to the new scene with the default backdrop.
      // Re-assert the scene's stored colour so the
      // consume-once changed flag trips again and the compositor pushes it to
      // the new renderer (same pattern as PREVIEW3D::Show).
      if (m_pContext  &&  m_pContext->Scene ())
         m_pContext->Scene ()->Background (m_pContext->Scene ()->Background ());
   }
}
