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
//
// Win32 derived class of RUBIDIUM::APP. Owns the single-instance
// mutex, WNDCLASSEXW + accelerator infrastructure, the message-pump loop,
// and the persisted window placement read/write.

#include "logger/ILogger.h"
#include "version.h"
#include "Brand.h"
#include "Resource.h"
#include "WinUtils.h"
#include "rmlui_sdl/RmlUi_SDL_Platform.h"

// Opt in to ComCtl32 v6 (themed common controls). Without this the process runs
// against the v5 assembly, where combobox drop-lists ignore post-creation sizing
// and CB_SETMINVISIBLE is a no-op. The manifest dependency is merged into the
// linker-generated application manifest.
#pragma comment(linker, "/manifestdependency:\"type='win32' "                  \
   "name='Microsoft.Windows.Common-Controls' version='6.0.0.0' "               \
   "processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

using namespace RUBIDIUM;

// REMOVE THIS
#define TEMPORARY_CONSOLE_WINDOW

// The loop wakes at least this often with no input, so windows that show a
// running clock (the inspector's Compositor tab, the Settings time) refresh.
static constexpr DWORD IDLE_WAKE_MS = 100;

static constexpr DWORD LAUNCH_WAIT_MS = 15000;
static constexpr DWORD LAUNCH_POLL_MS = 100;

static std::string GetAppDataDir ()
{
   std::string sPath;
   char        szPath[MAX_PATH] = {};

   if (SUCCEEDED (SHGetFolderPathA (nullptr, CSIDL_APPDATA, nullptr, 0, szPath)))
   {
      sPath = szPath;
      std::replace (sPath.begin (), sPath.end (), '\\', '/');
   }
   else
   {
      sPath = ".";
   }

   return sPath;
}

// ---------------------------------------------------------------------------
// Class: Impl
// ---------------------------------------------------------------------------

class APPNATIVE::Impl : public IAPPWINDOW, IUPDATER
{
public:
   Impl (APP* pApp) :
      m_pApp                  (pApp),
      m_hInstance             (GetModuleHandleA (nullptr)),
      m_hMutex                (NULL),
      m_hAccel                (NULL),
      m_pSneeze               (nullptr),
      m_pAppFrame_Active      (nullptr),
      m_pAppFrame_ActiveLast  (nullptr),
      m_bLaunched             (false)
   {
      if ((m_hMutex = CreateMutexA (NULL, TRUE, PRODUCT_MUTEX)) != NULL)
      {
         if (GetLastError () == ERROR_ALREADY_EXISTS)
         {
            m_bLaunched = true;

            CloseHandle (m_hMutex);
            m_hMutex = NULL;
         }
      }
   }

   ~Impl ()
   {
      if (m_hMutex != NULL)
      {
         ReleaseMutex (m_hMutex);
         CloseHandle (m_hMutex);
      }
   }

   // --- SINGLE INSTANCE

   // Hands this launch to the instance already running.
   void Launch_Forward ()
   {
      HWND  hWnd        = FindWindowA (PRODUCT_WINDOW_CLASS, NULL);
      DWORD dwProcessId = 0;

      // The other instance holds the mutex before it has a window, so a file
      // opened while it starts waits for one.
      for (DWORD dwWaited = 0; hWnd == NULL  &&  !m_sUrl_Launch.empty ()  &&  dwWaited < LAUNCH_WAIT_MS; dwWaited += LAUNCH_POLL_MS)
      {
         Sleep (LAUNCH_POLL_MS);
         hWnd = FindWindowA (PRODUCT_WINDOW_CLASS, NULL);
      }

      if (hWnd != NULL)
      {
         GetWindowThreadProcessId (hWnd, &dwProcessId);
         AllowSetForegroundWindow (dwProcessId);

         if (m_sUrl_Launch.empty ())
            PostMessageA (hWnd, WM_LAUNCH, 0, 0);
         else
         {
            COPYDATASTRUCT CopyDataStruct = {};
            DWORD_PTR      dwResult       = 0;

            CopyDataStruct.dwData = COPYDATA_LAUNCH;
            CopyDataStruct.cbData = static_cast<DWORD> (m_sUrl_Launch.size ());
            CopyDataStruct.lpData = m_sUrl_Launch.data ();

            SendMessageTimeoutA (hWnd, WM_COPYDATA, 0, reinterpret_cast<LPARAM> (&CopyDataStruct), SMTO_ABORTIFHUNG, LAUNCH_WAIT_MS, &dwResult);
         }
      }
   }

   // --- APPFRAME LIST MANAGEMENT

   bool Window_Create (APPFRAME* pAppFrame_From, SNEEZE::CONTEXT::eSESSION eSession, const std::string& sUrl = "")
   {
      APPFRAME_NATIVE* pAppFrame_Native = new APPFRAME_NATIVE (this, m_pSneeze, m_pApp->Logger ());
      APPFRAME*        pAppFrame        = pAppFrame_Native;

      pAppFrame_Native->Url_Launch (sUrl);

      m_apAppFrame.push_back (pAppFrame);

      if (pAppFrame->Init (pAppFrame_From, eSession) == nullptr)
      {
         Window_Destroy (pAppFrame);
      }

      return (pAppFrame != nullptr);
   }

   void Window_Destroy (APPFRAME* &pAppFrame)
   {
      delete pAppFrame;

      auto it = std::find (m_apAppFrame.begin (), m_apAppFrame.end (), pAppFrame);
      if (it != m_apAppFrame.end ())
      {
         m_apAppFrame.erase (it);
      }

      pAppFrame = nullptr;
   }

   // --- FONT LOADING

   bool LoadFonts ()
   {
      const char* pBasePath = SDL_GetBasePath ();
      std::string sFontsDir = std::string (pBasePath) + "fonts\\";

      static const char* asFontFiles[] =
      {
         "Inter\\Inter-Regular.ttf",
         "Inter\\Inter-Italic.ttf",
         "Inter\\Inter-Bold.ttf",
         "Inter\\Inter-BoldItalic.ttf",
         "Inter\\Inter-Medium.ttf",
         "Inter\\Inter-MediumItalic.ttf",
         "Inter\\Inter-SemiBold.ttf",
         "Inter\\Inter-SemiBoldItalic.ttf",
         "Inter\\Inter-Light.ttf",
         "Inter\\Inter-LightItalic.ttf",
         "JetBrainsMono\\JetBrainsMono-Regular.ttf",
         "JetBrainsMono\\JetBrainsMono-Bold.ttf",
         "JetBrainsMono\\JetBrainsMono-Italic.ttf",
         "MaterialSymbolsOutlined\\MaterialSymbolsOutlined.ttf",
      };

      bool bLoaded = true;

      SNEEZE::ENGINE::UI_GUARD uiGuard;   // serialize process-global RmlUi access

      for (const char* sFile : asFontFiles)
      {
         std::string sPath = sFontsDir + sFile;

         if (!Rml::LoadFontFace (sPath))
         {
            bLoaded = false;
            m_pApp->Logger ()->Log (LOGGER::kLOGLEVEL_Warning, "App", std::string ("Font not loaded: ") + sFile);
         }
      }

      if (bLoaded)
         m_pApp->sFontFamily ("Inter");

      return bLoaded;
   }

   // -----

   bool EventLoop (int& nResult)
   {
      bool bResult = true;
      MSG msg;
      SDL_Event Event;

      m_hAccel = LoadAccelerators (m_hInstance, MAKEINTRESOURCE (IDR_ACCEL));

      WPARAM nKey_Shortcut = 0;      // the key of the last shortcut, until another is pressed

      while (bResult)
      {
         while (bResult  &&  PeekMessageW (&msg, nullptr, 0, 0, PM_REMOVE))
         {
            if (msg.message == WM_QUIT)
            {
               nResult = (int)msg.wParam;
               bResult = false;
            }
            else
            {
               HWND hActive = m_pAppFrame_Active ? (HWND)m_pAppFrame_Active->NativeWindow () : HWND_DESKTOP;

               // A shortcut is done once for each press, however long it is held.
               bool bPress  = (msg.message == WM_KEYDOWN  &&  (HIWORD (msg.lParam) & KF_REPEAT) == 0);
               bool bRepeat = (msg.message == WM_KEYDOWN  &&  !bPress  &&  msg.wParam == nKey_Shortcut);

               if (bPress)
                  nKey_Shortcut = 0;

               if (!bRepeat)
               {
                  if (hActive != HWND_DESKTOP  &&  TranslateAcceleratorW (hActive, m_hAccel, &msg))
                     nKey_Shortcut = msg.wParam;
                  else
                  {
                     TranslateMessage (&msg);
                     DispatchMessageW (&msg);
                  }
               }
            }
         }

         if (bResult)
         {
            while (SDL_PollEvent (&Event))
               m_pApp->SDLWindow_Translate (Event);

            for (APPFRAME* pAppFrame : m_apAppFrame)
               pAppFrame->ProcessInput ();

            MsgWaitForMultipleObjects (0, nullptr, FALSE, IDLE_WAKE_MS, QS_ALLINPUT);
         }
      }

      return bResult;
   }

   // Fails, as it should, when WinMain attached to the console that launched us.
   void Console_Open ()
   {
#ifdef TEMPORARY_CONSOLE_WINDOW
      if (m_pApp->Storage_Get (SNEEZE::kSILO_SCOPE_PERMANENT_DEVICE, "developer.console", false).get<bool> ()  &&  AllocConsole () != FALSE)
      {
         ::FILE* pConsole;
         freopen_s (&pConsole, "CONOUT$", "w", stdout);
         freopen_s (&pConsole, "CONOUT$", "w", stderr);
      }
#endif
   }

   int Run ()
   {
      int nResult = 0;
      WNDCLASSEXW WndClassExW = { 0 };
      INITCOMMONCONTROLSEX iccex;

      if (m_bLaunched)
         Launch_Forward ();

      if (m_hMutex != NULL)
      {
         if (SetProcessDpiAwarenessContext (DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2) != FALSE)
         {
            iccex.dwSize = sizeof (iccex);
            iccex.dwICC = ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES;

            if (InitCommonControlsEx (&iccex) != FALSE)
            {
               WndClassExW.cbSize = sizeof (WNDCLASSEXW);
               WndClassExW.lpszClassName = PRODUCT_WINDOW_CLASS_W;
               WndClassExW.lpfnWndProc = APPFRAME_NATIVE::WndProc;
               WndClassExW.style = CS_HREDRAW | CS_VREDRAW;
               WndClassExW.hInstance = m_hInstance;
               WndClassExW.hIcon = LoadIconA (m_hInstance, MAKEINTRESOURCE (IDI_ICON1));
               WndClassExW.hIconSm = WndClassExW.hIcon;

               if (RegisterClassExW (&WndClassExW) != 0)
               {
                  m_pApp->Logger ()->Log (LOGGER::kLOGLEVEL_Info, "App", std::string (PRODUCT_NAME) + " " + std::string (RUBIDIUM_VERSION));

                  m_pSneeze = new SNEEZE::ENGINE (m_pApp);

                  if (m_pSneeze->Initialize ())
                  {
                     m_pApp->Storage_Open (m_pSneeze);

                     Console_Open ();

                     if (SDL_Init (SDL_INIT_VIDEO))
                     {
                        RubidiumRmlSystem_Install (m_pApp->Logger ());

                        SDL_AddEventWatch (APP::SDLWindow_Filter, m_pApp);

                        if (LoadFonts ())
                        {
                           if (Window_Create (nullptr, SNEEZE::CONTEXT::kSESSION_PERSISTENT, m_sUrl_Launch))
                           {
                              if (m_pApp->CreateUpdater (this))
                              {
                                 m_pApp->ShowReleaseNotesIfUpdated (m_apAppFrame.empty () ? nullptr : m_apAppFrame.front ()->NativeWindow ());

                                 EventLoop (nResult);
                              }

                              m_pApp->DestroyUpdater ();
                           }
                           else m_pApp->Logger ()->Log (LOGGER::kLOGLEVEL_Error, "App", "Failed to create application window");
                        }
                        else m_pApp->Logger ()->Log (LOGGER::kLOGLEVEL_Error, "App", "Failed to load fonts");

                        SDL_RemoveEventWatch (APP::SDLWindow_Filter, m_pApp);

                        SDL_Quit ();
                     }
                     else m_pApp->Logger ()->Log (LOGGER::kLOGLEVEL_Error, "App", std::string ("SDL_Init failed: ") + SDL_GetError ());

                     m_pApp->Storage_Close ();
                  }
                  else m_pApp->Logger ()->Log (LOGGER::kLOGLEVEL_Error, "App", "Failed to initialize Sneeze engine");

                  delete m_pSneeze;
                  m_pSneeze = nullptr;
               }
            }
         }
      }

      return nResult;
   }

   // ---------------------------------------------------------------------------
   // IAPPWINDOW
   // ---------------------------------------------------------------------------

   void Window_OnCreate (APPFRAME* pAppFrame, APPFRAME* pAppFrame_From, int &nX, int &nY, int &nWidth, int &nHeight, bool &bMaximized) override
   {
      if (pAppFrame_From != nullptr)
      {
         nX          = CW_USEDEFAULT;
         nY          = CW_USEDEFAULT;
         nWidth      = 1024;
         nHeight     = 768;
         bMaximized  = false;

         HWND hWnd = (HWND)pAppFrame_From->NativeWindow ();
         WINDOWPLACEMENT WindowPlacement = {};

         WindowPlacement.length = sizeof (WINDOWPLACEMENT);
         if (GetWindowPlacement (hWnd, &WindowPlacement))
         {
            RECT rc = WindowPlacement.rcNormalPosition;

            nWidth      = rc.right - rc.left;
            nHeight     = rc.bottom - rc.top;
            bMaximized  = false;  // TBD
         }
      }
      else
      {
         nlohmann::json jWindow = m_pApp->Storage_Get (SNEEZE::kSILO_SCOPE_PERMANENT_DEVICE, "window.browser", nlohmann::json::object ());

         nX           = jWindow.value ("x", 100);
         nY           = jWindow.value ("y", 100);
         nWidth       = jWindow.value ("width", 1280);
         nHeight      = jWindow.value ("height", 720);
         bMaximized   = jWindow.value ("maximized", false);
      }
   }

   void Window_OnDestroy (APPFRAME* pAppFrame) override
   {
      HWND hWnd = (HWND)pAppFrame->NativeWindow ();

      if (m_pAppFrame_Active == pAppFrame)
         m_pAppFrame_Active = nullptr;

      Window_Destroy (pAppFrame);

      if (m_apAppFrame.empty ())
      {
         WINDOWPLACEMENT WindowPlacement = {};
         WindowPlacement.length = sizeof (WINDOWPLACEMENT);

         if (GetWindowPlacement (hWnd, &WindowPlacement))
         {
            RECT Rect = WindowPlacement.rcNormalPosition;

            m_pApp->Storage_Set (SNEEZE::kSILO_SCOPE_PERMANENT_DEVICE, "window.browser", { {"x", Rect.left}, {"y", Rect.top}, {"width", Rect.right - Rect.left}, {"height", Rect.bottom - Rect.top}, {"maximized", WindowPlacement.showCmd == SW_SHOWMAXIMIZED} });
         }

         PostQuitMessage (0);
      }
   }

   void Window_OnFocus (APPFRAME* pAppFrame) override
   {
      m_pAppFrame_Active      = pAppFrame;
      m_pAppFrame_ActiveLast  = m_pAppFrame_Active;
   }

   void Window_OnBlur (APPFRAME* pAppFrame) override
   {
      if (m_pAppFrame_Active == pAppFrame)
      {
         m_pAppFrame_ActiveLast  = m_pAppFrame_Active;
         m_pAppFrame_Active      = nullptr;
      }
   }

   void Window_OnNew (APPFRAME* pAppFrame_From, SNEEZE::CONTEXT::eSESSION eSession) override
   {
      Window_Create (pAppFrame_From, eSession);
   }

   void Window_OnExit () override
   {
      for (auto pAppFrame : m_apAppFrame)
         PostMessage ((HWND)pAppFrame->NativeWindow (), WM_CLOSE, 0, 0);
   }

   void onUpdaterAvailable (bool bAvailable) override
   {
      HWND hWndParent = m_pAppFrame_Active ? (HWND)m_pAppFrame_Active->NativeWindow () : HWND_DESKTOP;

      int nResult;

      if (bAvailable)
         nResult = MessageBoxA (hWndParent, "An update is available. Would you like to install the update?", PRODUCT_NAME, MB_YESNO | MB_ICONINFORMATION);
      else 
         nResult = MessageBoxA (hWndParent, "No Update Available", PRODUCT_NAME, MB_OK | MB_ICONINFORMATION);

      if (nResult == IDYES)
      {
         m_pApp->ApplyUpdate ();

         Window_OnExit ();
      }
   }

   void onUpdaterFailed () override
   {
      HWND hWndParent = m_pAppFrame_Active ? (HWND)m_pAppFrame_Active->NativeWindow () : HWND_DESKTOP;

      MessageBoxA (hWndParent, "Could not check for updates. Please try again later.", PRODUCT_NAME, MB_OK | MB_ICONWARNING);
   }

   IUPDATER::ePROMPT onUpdaterPrompt (std::string& sMsg, std::string& sTitle) override
   {
      HWND hWndParent = m_pAppFrame_Active ? (HWND)m_pAppFrame_Active->NativeWindow () : HWND_DESKTOP;
      IUPDATER::ePROMPT eResult;

      int nResult = MessageBoxA (hWndParent, sMsg.c_str (), sTitle.c_str (), MB_YESNOCANCEL | MB_ICONINFORMATION);

      if (nResult == IDYES)
         eResult = IUPDATER::ePROMPT::kPROMPT_YES;
      else if (nResult == IDNO)
         eResult = IUPDATER::ePROMPT::kPROMPT_NO;
      else
         eResult = IUPDATER::ePROMPT::kPROMPT_CANCEL;

      return eResult;
   }

public:
   APP*                       m_pApp;
   HINSTANCE                  m_hInstance;
   HANDLE                     m_hMutex;
   HACCEL                     m_hAccel;

   SNEEZE::ENGINE*            m_pSneeze;
   std::vector<APPFRAME*>     m_apAppFrame;
   APPFRAME*                  m_pAppFrame_Active;
   APPFRAME*                  m_pAppFrame_ActiveLast;
   bool                       m_bLaunched;
   std::string                m_sUrl_Launch;
};

APPNATIVE* APPNATIVE::GetInstance ()
{
   static APPNATIVE instance;
   return &instance;
}

APPNATIVE::APPNATIVE () :
   APP (GetAppDataDir (), new ILOGGER_NATIVE (true)),
   m_pImpl (new Impl (this)) 
{
}

APPNATIVE::~APPNATIVE () 
{
   delete m_pImpl; 
}

int APPNATIVE::Run () 
{ 
   return m_pImpl->Run (); 
}

void APPNATIVE::Url_Launch (const std::string& sUrl)
{
   m_pImpl->m_sUrl_Launch = sUrl;
}
