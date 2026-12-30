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
// SDL platform entry (APPSDL) for macOS / Linux / iOS / Android. Mirrors
// App_Win32.cpp (APPNATIVE): Impl implements IAPPWINDOW; SDL event loop here.
//
// This is the minimum-viable orchestrator: one window, no single-instance
// mutex, no inspector toggle, no persisted window placement. Follow-up
// work will bring those features in alongside the RmlUi URL bar.

#include "shell/App_SDL.h"
#include "shell/AppFrame_SDL.h"
#include "rmlui_sdl/RmlUi_SDL_Platform.h"
//#include "shell/UrlBarRml.h"
#include "canvas/Canvas.h"

#include "logger/ILogger.h"
#include "version.h"
#include "Brand.h"

#include <SDL3/SDL.h>

#include <atomic>
#include <cstdlib>
#include <exception>
#include <filesystem>

#ifdef __ANDROID__
#include "xr/XrRuntime.h"
#include "shell/ChromeXr.h"
#include "vps/Vps.h"
#include <SDL3/SDL_system.h>
#include <android/log.h>
#include <jni.h>
#include <fstream>
#include <mutex>
#include <vector>
#endif

#ifdef __ANDROID__
static bool ExtractAndroidAsset (const std::string& sAssetPath, const std::string& sDestPath)
{
   bool bResult = false;
   SDL_IOStream* pIn = SDL_IOFromFile (sAssetPath.c_str (), "rb");

   if (pIn)
   {
      const Sint64 nSize = SDL_GetIOSize (pIn);

      if (nSize > 0)
      {
         std::vector<char> aBuffer (static_cast<size_t> (nSize));

         if (SDL_ReadIO (pIn, aBuffer.data (), static_cast<size_t> (nSize)) == static_cast<size_t> (nSize))
         {
            std::filesystem::create_directories (std::filesystem::path (sDestPath).parent_path ());
            std::ofstream Out (sDestPath, std::ios::binary);

            if (Out && Out.write (aBuffer.data (), nSize))
               bResult = true;
         }
      }

      SDL_CloseIO (pIn);
   }

   return bResult;
}
#endif

#if defined (__APPLE__)

#include <SDL3/SDL_vulkan.h>
#include <mach-o/dyld.h>
#include <cstdlib>

namespace
{

// Returns Contents/MacOS/ for the current executable (the .app's binary directory), empty string on failure.
std::string GetExecutableDir ()
{
   char sExe[4096] = {0};
   uint32_t nSize = sizeof (sExe);
   if (_NSGetExecutablePath (sExe, &nSize) != 0)
      return "";

   std::string sPath (sExe);
   std::string::size_type nLastSlash = sPath.find_last_of ('/');
   if (nLastSlash == std::string::npos)
      return "";
   return sPath.substr (0, nLastSlash);
}

void OnBeforeSDLInit (LOGGER* pLogger)
{
   // Set VK_ICD_FILENAMES to the bundled MoltenVK_icd.json before SDL reads it during Vulkan loader init.

   std::string sExeDir = GetExecutableDir ();
   if (!sExeDir.empty ()  &&  std::getenv ("VK_ICD_FILENAMES") == nullptr)
   {
      std::string sIcd = sExeDir + "/../Resources/MoltenVK_icd.json";
      setenv ("VK_ICD_FILENAMES", sIcd.c_str (), 0);
   }
}

void OnAfterSDLInit (LOGGER* pLogger)
{
   // macOS only delivers a window's activating click to the window *content*
   // when this hint is set. Without it, clicking an inactive Rubidium window
   // (e.g. while a terminal holds focus) merely activates the window and the
   // click is swallowed -- so our custom RmlUi window controls (the traffic-
   // light close / minimize / zoom buttons, tabs, the URL bar) appear to need a
   // double-click: one to focus, one to act. AppKit special-cases the *native*
   // traffic lights to act on the first click; since we hide those and draw our
   // own into #caption, we opt into the same one-click behavior here.
   SDL_SetHint (SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");

   // After SDL_Init, force SDL to load libMoltenVK.dylib by full path so it doesn't fall back to dlopen's default search (which skips Contents/MacOS/).

   std::string sExeDir = GetExecutableDir ();
   if (!sExeDir.empty ())
   {
      std::string sDylib = sExeDir + "/libMoltenVK.dylib";
      if (!SDL_Vulkan_LoadLibrary (sDylib.c_str ()))
         pLogger->Log (LOGGER::kLOGLEVEL_Warning, "App", std::string ("SDL_Vulkan_LoadLibrary failed: ") + SDL_GetError ());
   }
}

} // namespace

#elif defined(__ANDROID__) || defined(RUBIDIUM_IOS)

namespace
{

void OnBeforeSDLInit (LOGGER* pLogger)
{
   // Force landscape on mobile so SDL doesn't briefly create the window in
   // the device's natural (portrait) orientation and then rotate, which
   // otherwise causes Filament to be initialized with stale dimensions.

   SDL_SetHint (SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");

#ifdef RUBIDIUM_PLATFORM_QUEST
   // Quest pauses the activity (and destroys the SurfaceView) whenever the
   // headset is doffed or OpenXR takes the compositor. SDL's default pause
   // path blocks the native thread waiting for a window that will never come.
   SDL_SetHint ("SDL_ANDROID_BLOCK_ON_PAUSE", "0");
   (void) pLogger;
#endif
}

void OnAfterSDLInit (LOGGER* pLogger)
{
}

} // namespace

#else

namespace
{

void OnBeforeSDLInit (LOGGER* pLogger)
{
   // Prefer the X11 video driver (falling back to Wayland if X11 is
   // unavailable). The Wayland protocol has no per-window icon concept, so
   // SDL_SetWindowIcon is a silent no-op there and the taskbar shows a generic
   // icon; X11 / XWayland honour _NET_WM_ICON (which WSLg also surfaces in the
   // Windows taskbar). An explicit SDL_VIDEODRIVER env var still wins.
   if (std::getenv ("SDL_VIDEODRIVER") == nullptr)
      SDL_SetHint (SDL_HINT_VIDEO_DRIVER, "x11,wayland");
}

void OnAfterSDLInit (LOGGER* pLogger)
{
}

} // namespace

#endif

#ifdef __ANDROID__
namespace
{
   // Java MainActivity.nativeUrlSubmitted runs on the UI thread. Stash the
   // URL here and apply it on the SDL loop so DestroyContext/CreateContext
   // never run against a live compositor from JNI.
   std::mutex  g_mxPendingUrl;
   std::string g_sPendingUrl;
   bool        g_bPendingUrl = false;

   std::mutex  g_mxPendingMap;
   std::string g_sPendingMap;
   bool        g_bPendingMap = false;
   bool        g_bMapPickerShown = false;
   std::mutex  g_mxPendingAr;
   bool        g_bPendingAr = false;
   bool        g_bPendingArOn = false;
   std::mutex  g_mxPendingSkip;
   bool        g_bPendingSkip = false;
   std::mutex  g_mxRot;
   bool        g_bRot = false;
   float       g_aRot[9] = { 1.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 1.f };

   void AndroidShowMapPicker (const std::vector<SNEEZE::DEP::VPS::MAP>& aMap)
   {
      JNIEnv* env = static_cast<JNIEnv*> (SDL_GetAndroidJNIEnv ());
      jobject activity = static_cast<jobject> (SDL_GetAndroidActivity ());

      if (env  &&  activity  &&  !aMap.empty ())
      {
         jclass cls = env->GetObjectClass (activity);
         jmethodID mid = env->GetMethodID (cls, "showMapPicker", "([Ljava/lang/String;[Ljava/lang/String;)V");
         jclass clsString = env->FindClass ("java/lang/String");
         jobjectArray jLabel = env->NewObjectArray (static_cast<jsize> (aMap.size ()), clsString, nullptr);
         jobjectArray jId = env->NewObjectArray (static_cast<jsize> (aMap.size ()), clsString, nullptr);

         for (size_t nMap = 0; nMap < aMap.size (); ++nMap)
         {
            std::string sLabel = aMap[nMap].sName.empty () ? ("Unnamed [" + aMap[nMap].sId + "]") : aMap[nMap].sName;
            jstring jLabelOne = env->NewStringUTF (sLabel.c_str ());
            jstring jIdOne = env->NewStringUTF (aMap[nMap].sId.c_str ());
            env->SetObjectArrayElement (jLabel, static_cast<jsize> (nMap), jLabelOne);
            env->SetObjectArrayElement (jId, static_cast<jsize> (nMap), jIdOne);
            env->DeleteLocalRef (jLabelOne);
            env->DeleteLocalRef (jIdOne);
         }

         if (mid)
            env->CallVoidMethod (activity, mid, jLabel, jId);

         env->DeleteLocalRef (jLabel);
         env->DeleteLocalRef (jId);
         env->DeleteLocalRef (clsString);
         env->DeleteLocalRef (cls);
         env->DeleteLocalRef (activity);
      }
   }
}

extern "C" JNIEXPORT void JNICALL
Java_com_rp1_Rubidium_MainActivity_nativeArSet (JNIEnv* /*env*/, jclass /*cls*/, jboolean bOn)
{
   std::lock_guard<std::mutex> lock (g_mxPendingAr);
   g_bPendingAr = true;
   g_bPendingArOn = (bOn == JNI_TRUE);
}

extern "C" JNIEXPORT void JNICALL
Java_com_rp1_Rubidium_MainActivity_nativeVpsSkip (JNIEnv* /*env*/, jclass /*cls*/)
{
   std::lock_guard<std::mutex> lock (g_mxPendingSkip);
   g_bPendingSkip = true;
}

extern "C" JNIEXPORT void JNICALL
Java_com_rp1_Rubidium_MainActivity_nativeArRotation (JNIEnv* env, jclass /*cls*/, jfloatArray jR)
{
   if (env  &&  jR  &&  env->GetArrayLength (jR) >= 9)
   {
      jfloat aR[9];
      env->GetFloatArrayRegion (jR, 0, 9, aR);
      std::lock_guard<std::mutex> lock (g_mxRot);
      for (int i = 0; i < 9; i++)
         g_aRot[i] = aR[i];
      g_bRot = true;
   }
}

extern "C" JNIEXPORT void JNICALL
Java_com_rp1_Rubidium_MainActivity_nativeMapSelected (JNIEnv* env, jclass /*cls*/, jstring jId)
{
   if (jId)
   {
      const char* pszId = env->GetStringUTFChars (jId, nullptr);

      if (pszId)
      {
         std::lock_guard<std::mutex> lock (g_mxPendingMap);
         g_sPendingMap = pszId;
         g_bPendingMap = true;
         env->ReleaseStringUTFChars (jId, pszId);
      }
   }
}

extern "C" JNIEXPORT void JNICALL
Java_com_rp1_Rubidium_MainActivity_nativeUrlSubmitted (JNIEnv* env, jclass /*cls*/, jstring jUrl)
{
   if (jUrl)
   {
      const char* pszUrl = env->GetStringUTFChars (jUrl, nullptr);

      if (pszUrl)
      {
         std::lock_guard<std::mutex> lock (g_mxPendingUrl);
         g_sPendingUrl = pszUrl;
         g_bPendingUrl = true;
         env->ReleaseStringUTFChars (jUrl, pszUrl);
      }
   }
}

extern "C" JNIEXPORT void JNICALL
Java_com_rp1_Rubidium_MainActivity_nativeUrlTextChanged (JNIEnv* env, jclass /*cls*/, jstring jUrl)
{
   if (jUrl)
   {
      const char* pszUrl = env->GetStringUTFChars (jUrl, nullptr);

      if (pszUrl)
      {
         RUBIDIUM::CHROME_XR::GetInstance ().SetUrl (pszUrl, false);
         env->ReleaseStringUTFChars (jUrl, pszUrl);
      }
   }
}

static void AndroidCallActivityVoid (const char* sMethod)
{
   JNIEnv* env = static_cast<JNIEnv*> (SDL_GetAndroidJNIEnv ());
   jobject activity = static_cast<jobject> (SDL_GetAndroidActivity ());

   if (env  &&  activity  &&  sMethod)
   {
      jclass cls = env->GetObjectClass (activity);
      jmethodID mid = env->GetMethodID (cls, sMethod, "()V");

      if (mid)
         env->CallVoidMethod (activity, mid);

      env->DeleteLocalRef (cls);
      env->DeleteLocalRef (activity);
   }
}
#endif

static std::string GetAppDataDir ()
{
   std::string sPath;

#ifdef __ANDROID__
   const char* pszStorage = SDL_GetAndroidInternalStoragePath ();
   sPath = pszStorage ? std::string (pszStorage) : std::string (".");
#elif defined(__APPLE__)
   const char* pszHome = std::getenv ("HOME");
   sPath = pszHome ? std::string (pszHome) + "/Library/Application Support" : std::string (".");
#else
   const char* pszHome = std::getenv ("HOME");
   if (pszHome == nullptr)
      pszHome = "/tmp";

   sPath = std::string (pszHome) + "/.config";
   std::filesystem::create_directories (sPath);
#endif

   return sPath;
}

using namespace RUBIDIUM;

namespace
{
   std::atomic<bool>      g_bShuttingDown { false };
   std::terminate_handler g_pPrevTerminate = nullptr;

   // Filament (halogen) can throw utils::PostconditionPanic ("enumerate size
   // error") from its OWN backend thread during Vulkan teardown on software
   // drivers (llvmpipe / WSL). That throw is on a thread we don't own, so it
   // can't be caught and would abort() the process with a core dump on exit.
   // During shutdown, exit cleanly instead; outside shutdown, fall back to the
   // normal terminate behavior so genuine crashes still surface.
   void OnTerminate ()
   {
      if (g_bShuttingDown.load ())
         std::_Exit (0);

      if (g_pPrevTerminate)
         g_pPrevTerminate ();
      std::abort ();
   }
}

static const char* g_szLogLevels[LOGGER::kLOGLEVEL_COUNT] = { "trace", "info", "warning", "error", "off" };

namespace
{
   bool IsMovementKey (SDL_Keycode Key)
   {
      bool bResult = false;

      switch (Key)
      {
         case SDLK_W:
         case SDLK_A:
         case SDLK_S:
         case SDLK_D:
         case SDLK_Q:
         case SDLK_E:
         case SDLK_LEFT:
         case SDLK_RIGHT:
         case SDLK_UP:
         case SDLK_DOWN:
            bResult = true;
            break;

         default:
            break;
      }

      return bResult;
   }
}

class APPSDL::Impl : public IAPPWINDOW, IUPDATER
{
public:
   Impl (APP* pApp) :
      m_pApp                  (pApp),
      m_pSneeze               (nullptr),
      m_pUpdater              (nullptr),
      m_pAppFrame_Active      (nullptr),
      m_pAppFrame_ActiveLast  (nullptr),
      m_bQuit                 (false),
      m_bUserExit             (false),
      m_nPendingUpdate        (0),
      m_nReleaseNotesDeferFrames (0)
   {
   }

   ~Impl ()
   {
   }

   bool LoadFonts ()
   {
#ifdef __ANDROID__
      const char* pStorage = SDL_GetAndroidInternalStoragePath ();
      std::string sFontsDir = pStorage ? (std::string (pStorage) + "/fonts/") : std::string ();
#else
      const char* pBasePath = SDL_GetBasePath ();
      std::string sFontsDir = std::string (pBasePath) + "fonts/";
#endif

      static const char* asFontFiles[] =
      {
         "Inter/Inter-Regular.ttf",
         "Inter/Inter-Italic.ttf",
         "Inter/Inter-Bold.ttf",
         "Inter/Inter-BoldItalic.ttf",
         "Inter/Inter-Medium.ttf",
         "Inter/Inter-MediumItalic.ttf",
         "Inter/Inter-SemiBold.ttf",
         "Inter/Inter-SemiBoldItalic.ttf",
         "Inter/Inter-Light.ttf",
         "Inter/Inter-LightItalic.ttf",
         "JetBrainsMono/JetBrainsMono-Regular.ttf",
         "JetBrainsMono/JetBrainsMono-Bold.ttf",
         "JetBrainsMono/JetBrainsMono-Italic.ttf",
         "MaterialSymbolsOutlined/MaterialSymbolsOutlined.ttf",
      };

      bool bLoaded = true;

#ifdef __ANDROID__
      if (sFontsDir.empty ())
         bLoaded = false;
#endif

      for (const char* sFile : asFontFiles)
      {
         std::string sPath = sFontsDir + sFile;

#ifdef __ANDROID__
         if (bLoaded && !ExtractAndroidAsset (std::string ("fonts/") + sFile, sPath))
         {
            bLoaded = false;
            m_pApp->Logger ()->Log (LOGGER::kLOGLEVEL_Warning, "App", std::string ("Font asset missing: ") + sFile);
         }
         else if (bLoaded && !Rml::LoadFontFace (sPath))
         {
            bLoaded = false;
            m_pApp->Logger ()->Log (LOGGER::kLOGLEVEL_Warning, "App", std::string ("Font not loaded: ") + sFile);
         }
#else
         if (!Rml::LoadFontFace (sPath))
         {
            bLoaded = false;
            m_pApp->Logger ()->Log (LOGGER::kLOGLEVEL_Warning, "App", std::string ("Font not loaded: ") + sFile);
         }
#endif
      }

      if (bLoaded)
         m_pApp->sFontFamily ("Inter");

      return bLoaded;
   }

   bool EventLoop (int& nResult)
   {
#ifdef RUBIDIUM_PLATFORM_QUEST
      __android_log_print (ANDROID_LOG_INFO, "Rubidium", "Quest event loop running");
#endif
      while (!m_bQuit)
      {
         bool bInputProcessedThisFrame = false;

         SDL_PumpEvents ();

#ifdef __ANDROID__
         std::string sPendingUrl;
         bool        bPendingUrl = false;

         {
            std::lock_guard<std::mutex> lock (g_mxPendingUrl);

            if (g_bPendingUrl)
            {
               sPendingUrl   = g_sPendingUrl;
               g_bPendingUrl = false;
               bPendingUrl   = true;
            }
         }

         if (bPendingUrl  &&  !m_apAppFrame.empty ())
         {
            if (sPendingUrl.find ("vps.json") != std::string::npos)
               g_bMapPickerShown = false;
            static_cast<APPFRAME_SDL*> (m_apAppFrame.front ())->Chrome_OnUrlSubmit (sPendingUrl);
         }

         std::string sPendingMap;
         bool        bPendingMap = false;

         {
            std::lock_guard<std::mutex> lock (g_mxPendingMap);

            if (g_bPendingMap)
            {
               sPendingMap   = g_sPendingMap;
               g_bPendingMap = false;
               bPendingMap   = true;
            }
         }

         if (bPendingMap  &&  m_pSneeze  &&  m_pSneeze->Vps ())
            m_pSneeze->Vps ()->Map_Select (sPendingMap);

         bool bPendingAr = false;
         bool bPendingArOn = false;
         {
            std::lock_guard<std::mutex> lock (g_mxPendingAr);
            if (g_bPendingAr)
            {
               g_bPendingAr = false;
               bPendingAr = true;
               bPendingArOn = g_bPendingArOn;
            }
         }

         if (bPendingAr  &&  !m_apAppFrame.empty ())
            static_cast<APPFRAME_SDL*> (m_apAppFrame.front ())->Passthrough_User (bPendingArOn);

         bool bPendingSkip = false;
         {
            std::lock_guard<std::mutex> lock (g_mxPendingSkip);
            if (g_bPendingSkip)
            {
               g_bPendingSkip = false;
               bPendingSkip = true;
            }
         }

         if (bPendingSkip)
         {
            if (m_pSneeze  &&  m_pSneeze->Vps ())
               m_pSneeze->Vps ()->Skip ();
            if (!m_apAppFrame.empty ())
               static_cast<APPFRAME_SDL*> (m_apAppFrame.front ())->Track_Clear ();
         }

         float aRot[9];
         bool  bRot = false;
         {
            std::lock_guard<std::mutex> lock (g_mxRot);
            if (g_bRot)
            {
               for (int i = 0; i < 9; i++)
                  aRot[i] = g_aRot[i];
               bRot = true;
            }
         }

         if (bRot  &&  !m_apAppFrame.empty ())
            static_cast<APPFRAME_SDL*> (m_apAppFrame.front ())->Track_Orientation (aRot);

         if (!g_bMapPickerShown  &&  m_pSneeze  &&  m_pSneeze->Vps ()  &&  m_pSneeze->Vps ()->Maps_Ready ())
         {
            std::vector<SNEEZE::DEP::VPS::MAP> aMap;
            m_pSneeze->Vps ()->Maps (aMap);
            if (!aMap.empty ())
            {
               g_bMapPickerShown = true;
               AndroidShowMapPicker (aMap);
            }
         }

#ifdef RUBIDIUM_PLATFORM_QUEST
         bool bHardwareUrl = false;
         if (m_pSneeze  &&  m_pSneeze->XrRuntime ())
            bHardwareUrl = m_pSneeze->XrRuntime ()->ConsumeUrlFocus ();
         if (bHardwareUrl)
            CHROME_XR::GetInstance ().ShowToolbar ();

         CHROME_XR::GetInstance ().Tick (m_pSneeze);

         if (bHardwareUrl  ||  CHROME_XR::GetInstance ().ConsumeKeyboard ())
         {
            CHROME_XR::GetInstance ().Focus ();
            AndroidCallActivityVoid ("requestUrlKeyboard");
         }

         if (CHROME_XR::GetInstance ().ConsumePassthrough ()  &&  !m_apAppFrame.empty ())
         {
            bool bOn = static_cast<APPFRAME_SDL*> (m_apAppFrame.front ())->Passthrough_Toggle ();
            CHROME_XR::GetInstance ().Passthrough (bOn);
         }
#endif
#endif

         // Defer the "Release Notes" popup until the chrome window has pumped for a
         // few frames. On Linux/X11 a popup created + shown on the very first
         // EventLoop pass often never maps or composites (same class of failure
         // as showing before the loop at all -- see the note in Run ()).
         if (m_nReleaseNotesDeferFrames > 0)
         {
            m_nReleaseNotesDeferFrames--;

#ifndef RUBIDIUM_PLATFORM_QUEST
            if (m_nReleaseNotesDeferFrames == 0)
               m_pApp->ShowReleaseNotesIfUpdated (m_apAppFrame.empty () ? nullptr : m_apAppFrame.front ()->NativeWindow ());
#endif
         }

         SDL_Event ev;
         while (SDL_PeepEvents (&ev, 1, SDL_GETEVENT, SDL_EVENT_QUIT, SDL_EVENT_QUIT) > 0)
         {
#ifdef RUBIDIUM_PLATFORM_QUEST
            // Quest destroys the Android surface when the immersive compositor
            // takes over. SDL turns that into QUIT, and SDLActivity.finish()
            // then drops the headset to black. The OpenXR session is the
            // window; leave only when the user asks to exit.
            if (m_bUserExit)
               m_bQuit = true;
            else
               __android_log_print (ANDROID_LOG_INFO, "Rubidium", "Ignoring SDL quit; OpenXR session stays up");
#else
            m_bQuit = true;
#endif
         }

         while (SDL_PeepEvents (&ev, 1, SDL_GETEVENT, SDL_EVENT_WINDOW_CLOSE_REQUESTED, SDL_EVENT_WINDOW_CLOSE_REQUESTED) > 0)
         {
            APPFRAME* pCloseFrame = nullptr;

            for (APPFRAME* pAppFrame : m_apAppFrame)
            {
               SDL_Window* pWindow = static_cast<SDL_Window*> (pAppFrame->NativeWindow ());
               if (pWindow  &&  SDL_GetWindowID (pWindow) == ev.window.windowID)
                  pCloseFrame = pAppFrame;
            }

            // Destroy just the requested window; quit only when the last app
            // window closes (handled in Window_OnDestroy). Non-app windows
            // (inspector, menu popup) route to their own ISDLWINDOW handler.
            if (pCloseFrame)
               Window_OnDestroy (pCloseFrame);
            else
               m_pApp->SDLWindow_Translate (ev);
         }

#ifdef __ANDROID__
         while (SDL_PeepEvents (&ev, 1, SDL_GETEVENT, SDL_EVENT_GAMEPAD_BUTTON_DOWN, SDL_EVENT_GAMEPAD_BUTTON_DOWN) > 0)
         {
#ifdef RUBIDIUM_PLATFORM_QUEST
            if (ev.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH
             || ev.gbutton.button == SDL_GAMEPAD_BUTTON_START
             || ev.gbutton.button == SDL_GAMEPAD_BUTTON_BACK)
            {
               CHROME_XR::GetInstance ().ShowToolbar ();
               CHROME_XR::GetInstance ().Focus ();
               AndroidCallActivityVoid ("requestUrlKeyboard");
            }
#endif
         }
#endif

         // Route mouse + keyboard events to the per-window Canvas so viewport
         // input works (drag-rotate, scroll-zoom, +/- keys). The Win32 loop
         // does this via SDLWindow_Translate; the SDL loop previously consumed
         // only QUIT / CLOSE / RESIZE and dropped these.
         while (SDL_PeepEvents (&ev, 1, SDL_GETEVENT, SDL_EVENT_MOUSE_MOTION, SDL_EVENT_MOUSE_WHEEL) > 0)
         {
#if defined(RUBIDIUM_PLATFORM_LINUX) || defined(RUBIDIUM_PLATFORM_MACOS)
            for (APPFRAME* pAppFrame : m_apAppFrame)
               static_cast<APPFRAME_SDL*> (pAppFrame)->DismissChromeMenuIfClickOutside (ev);
#endif

#if defined(RUBIDIUM_PLATFORM_MACOS)
            // The Metal viewport is a subview of the chrome window, so its mouse
            // events arrive tagged with the chrome window ID. Forward viewport-
            // region events to the active tab's canvas; only hand the event to
            // chrome RmlUi when no canvas consumed it.
            bool bCanvasConsumed = false;
            for (APPFRAME* pAppFrame : m_apAppFrame)
               if (static_cast<APPFRAME_SDL*> (pAppFrame)->RouteViewportMouse (ev))
                  bCanvasConsumed = true;

            if (!bCanvasConsumed)
               m_pApp->SDLWindow_Translate (ev);
#else
            m_pApp->SDLWindow_Translate (ev);
#endif
         }

         while (SDL_PeepEvents (&ev, 1, SDL_GETEVENT, SDL_EVENT_WINDOW_FOCUS_GAINED, SDL_EVENT_WINDOW_FOCUS_LOST) > 0)
            m_pApp->SDLWindow_Translate (ev);

         // Fullscreen transitions reach the chrome so it can re-assert its
         // macOS title-bar configuration (the native green-button fullscreen
         // toggles the NSWindow style mask and drops those attributes on exit,
         // mispositioning the traffic-light buttons).
         while (SDL_PeepEvents (&ev, 1, SDL_GETEVENT, SDL_EVENT_WINDOW_ENTER_FULLSCREEN, SDL_EVENT_WINDOW_LEAVE_FULLSCREEN) > 0)
            m_pApp->SDLWindow_Translate (ev);

         while (SDL_PeepEvents (&ev, 1, SDL_GETEVENT, SDL_EVENT_KEY_DOWN, SDL_EVENT_TEXT_INPUT) > 0)
         {
            if (ev.type == SDL_EVENT_KEY_DOWN  ||  ev.type == SDL_EVENT_KEY_UP)
            {
               if (m_pAppFrame_Active)
                  static_cast<APPFRAME_SDL*> (m_pAppFrame_Active)->ApplyMovementKeyEvent (ev);

               // Feed movement on the first KEY_DOWN so a quick tap is not missed
               // between 16 ms ProcessInput polls (matches Win32 waking on key down).
               if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat && IsMovementKey (ev.key.key))
               {
                  for (APPFRAME* pAppFrame : m_apAppFrame)
                     pAppFrame->ProcessInput ();

                  bInputProcessedThisFrame = true;
               }
            }

            // F12 opens / raises the RmlUi Inspector (mirrors the Win32 F12
            // accelerator). It only ever shows the window -- ToggleInspector is
            // show-only, so the sole close path is the inspector's own X button,
            // matching the Windows and macOS builds. Consume it here so it never
            // reaches the viewport.
            //
            // Scope it to the frame that owns the focused window. On Linux the
            // canvas is a reparented X11 child, and when the 3D viewport has
            // focus SDL may report an unrecognized (or zero) key windowID, so
            // OwnsWindowID (ev.key.windowID) matches nothing and F12 would be a
            // no-op. Fall back to the SDL keyboard-focus window, then to the
            // front frame, so F12 always opens the inspector regardless of which
            // sub-window (chrome, canvas, or none) currently holds focus.
            if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_F12 && !ev.key.repeat)
            {
               APPFRAME_SDL* pTarget = nullptr;

               for (APPFRAME* pAppFrame : m_apAppFrame)
                  if (static_cast<APPFRAME_SDL*> (pAppFrame)->OwnsWindowID (ev.key.windowID))
                     pTarget = static_cast<APPFRAME_SDL*> (pAppFrame);

               if (!pTarget)
               {
                  SDL_Window*  pFocus   = SDL_GetKeyboardFocus ();
                  SDL_WindowID nFocusID = pFocus ? SDL_GetWindowID (pFocus) : 0;

                  for (APPFRAME* pAppFrame : m_apAppFrame)
                     if (static_cast<APPFRAME_SDL*> (pAppFrame)->OwnsWindowID (nFocusID))
                        pTarget = static_cast<APPFRAME_SDL*> (pAppFrame);
               }

               if (!pTarget  &&  !m_apAppFrame.empty ())
                  pTarget = static_cast<APPFRAME_SDL*> (m_apAppFrame.back ());

               if (pTarget)
                  pTarget->ToggleInspector ();

               continue;
            }

            // F5 reloads the active tab; holding Ctrl (Ctrl+F5, also the older
            // Ctrl+Alt+F5) reloads with a cache reset (hard reload), matching
            // Chrome. Mirrors the Win32 IDR_ACCEL F5 accelerators. Consume it
            // here so it never reaches the viewport.
            if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_F5 && !ev.key.repeat)
            {
               bool bReset = (ev.key.mod & SDL_KMOD_CTRL) != 0;
               for (APPFRAME* pAppFrame : m_apAppFrame)
                  if (static_cast<APPFRAME_SDL*> (pAppFrame)->OwnsWindowID (ev.key.windowID))
                     static_cast<APPFRAME_SDL*> (pAppFrame)->Reload (bReset);
               continue;
            }

#if defined(RUBIDIUM_PLATFORM_MACOS)
            // macOS: Command+R reloads the active tab, Command+Shift+R reloads
            // with a cache reset (hard reload) -- the standard Chrome/Safari
            // shortcuts on the Mac. Consume it here so it never reaches the
            // viewport. (F5 / Ctrl+F5 also work above.)
            if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_R && !ev.key.repeat
                && (ev.key.mod & SDL_KMOD_GUI))
            {
               bool bReset = (ev.key.mod & SDL_KMOD_SHIFT) != 0;
               for (APPFRAME* pAppFrame : m_apAppFrame)
                  if (static_cast<APPFRAME_SDL*> (pAppFrame)->OwnsWindowID (ev.key.windowID))
                     static_cast<APPFRAME_SDL*> (pAppFrame)->Reload (bReset);
               continue;
            }
#else
            // Linux: Ctrl+R reloads the active tab, Ctrl+Shift+R reloads with a
            // cache reset (hard reload) -- the standard Chrome shortcuts, matching
            // the Win32 Ctrl+R / Ctrl+Shift+R accelerators. Consume it here so it
            // never reaches the viewport. (F5 / Ctrl+F5 also work above.)
            if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_R && !ev.key.repeat
                && (ev.key.mod & SDL_KMOD_CTRL))
            {
               bool bReset = (ev.key.mod & SDL_KMOD_SHIFT) != 0;
               for (APPFRAME* pAppFrame : m_apAppFrame)
                  if (static_cast<APPFRAME_SDL*> (pAppFrame)->OwnsWindowID (ev.key.windowID))
                     static_cast<APPFRAME_SDL*> (pAppFrame)->Reload (bReset);
               continue;
            }
#endif

            m_pApp->SDLWindow_Translate (ev);
         }

         if (!bInputProcessedThisFrame)
         {
            for (APPFRAME* pAppFrame : m_apAppFrame)
               pAppFrame->ProcessInput ();
         }

         ProcessPendingUpdate ();

         SDL_Delay (16);
      }

      nResult = 0;

      return true;
   }

   bool Window_Create (APPFRAME* pAppFrame_From, SNEEZE::CONTEXT::eSESSION eSession)
   {
      APPFRAME* pAppFrame = new APPFRAME_NATIVE (this, m_pSneeze, m_pApp->Logger ());

      m_apAppFrame.push_back (pAppFrame);

      if (pAppFrame->Init (pAppFrame_From, eSession) == nullptr)
      {
         Window_Destroy (pAppFrame);
      }

      return (pAppFrame != nullptr);
   }

   void Window_Destroy (APPFRAME*& pAppFrame)
   {
      delete pAppFrame;

      auto it = std::find (m_apAppFrame.begin (), m_apAppFrame.end (), pAppFrame);
      if (it != m_apAppFrame.end ())
      {
         m_apAppFrame.erase (it);
      }

      pAppFrame = nullptr;
   }

   int Run ()
   {
      SNEEZE::ENGINE::CONFIG Config;

      g_pPrevTerminate = std::set_terminate (&OnTerminate);

      int nResult = 0;

      int nLevel;
      nlohmann::json jSettings = m_pApp->Settings ();

      std::string sLevel = jSettings["logger"]["level"];
      for (nLevel = 0; nLevel < LOGGER::kLOGLEVEL_COUNT && sLevel.compare (g_szLogLevels[nLevel]) != 0; nLevel++);
      m_pApp->Logger ()->LogLevel (static_cast<LOGGER::eLOGLEVEL> (nLevel));

      m_pApp->Logger ()->Log (LOGGER::kLOGLEVEL_Info, "App", std::string (PRODUCT_NAME) + " " + std::string (RUBIDIUM_VERSION));

      OnBeforeSDLInit (m_pApp->Logger ());

#ifdef __ANDROID__
      const Uint32 nSdlFlags = SDL_INIT_VIDEO | SDL_INIT_GAMEPAD;
#else
      const Uint32 nSdlFlags = SDL_INIT_VIDEO;
#endif

      Config.bGuides_Body  = jSettings["developer"]["guides"]["body"];
      Config.bGuides_Orbit = jSettings["developer"]["guides"]["orbit"];
      Config.bLabels_Body  = jSettings["developer"]["labels"]["body"];
      Config.Default       = m_pApp->User_Default ();

      if (SDL_Init (nSdlFlags))
      {
         OnAfterSDLInit (m_pApp->Logger ());

#ifdef __ANDROID__
         ExtractAndroidAsset ("vps.json", m_pApp->sAppDataPath () + "/vps.json");
#endif

         m_pSneeze = new SNEEZE::ENGINE (m_pApp);

         if (m_pSneeze->Initialize (Config))
         {
            RubidiumRmlSystem_Install (m_pApp->Logger ());

            SDL_AddEventWatch (APP::SDLWindow_Filter, m_pApp);

            if (LoadFonts ())
            {
               if (Window_Create (nullptr, SNEEZE::CONTEXT::kSESSION_PERSISTENT))
               {
#ifdef RUBIDIUM_PLATFORM_QUEST
                  CHROME_XR::GetInstance ().Initialize ();
#endif
                  if (m_pApp->CreateUpdater (this))
                  {
                     m_nReleaseNotesDeferFrames = 8;

                     EventLoop (nResult);
                  }

                  m_pApp->DestroyUpdater ();
               }
               else m_pApp->Logger ()->Log (LOGGER::kLOGLEVEL_Error, "App", "Failed to create application window");
            }
            else m_pApp->Logger ()->Log (LOGGER::kLOGLEVEL_Error, "App", "Failed to load fonts");

            SDL_RemoveEventWatch (APP::SDLWindow_Filter, m_pApp);
         }
         else m_pApp->Logger ()->Log (LOGGER::kLOGLEVEL_Error, "App", "Failed to initialize Sneeze engine");

#ifdef RUBIDIUM_PLATFORM_QUEST
         CHROME_XR::GetInstance ().Shutdown ();
#endif

         g_bShuttingDown.store (true);

         delete m_pSneeze;
         m_pSneeze = nullptr;

         SDL_Quit ();
      }
      else m_pApp->Logger ()->Log (LOGGER::kLOGLEVEL_Error, "App", std::string ("SDL_Init failed: ") + SDL_GetError ());

      return nResult;
   }

   void Window_OnCreate (APPFRAME* /*pAppFrame*/, APPFRAME* /*pAppFrame_From*/, int& /*nX*/, int& /*nY*/, int& /*nWidth*/, int& /*nHeight*/, bool& /*bMaximized*/) override 
   {
   }

   void Window_OnDestroy (APPFRAME* pAppFrame) override
   {
      APPFRAME* pTarget = pAppFrame;
      Window_Destroy (pTarget);

      if (m_apAppFrame.empty ())
         m_bQuit = true;
   }

   void Window_OnFocus   (APPFRAME* /*pAppFrame*/) override {}
   void Window_OnBlur    (APPFRAME* /*pAppFrame*/) override {}

   void Window_OnNew (APPFRAME* pAppFrame_From, SNEEZE::CONTEXT::eSESSION eSession) override
   {
      Window_Create (pAppFrame_From, eSession);
   }

   void Window_OnExit () override
   {
      m_bUserExit = true;
      m_bQuit = true;
   }

   void onUpdaterAvailable (bool bAvailable) override
   {
      m_nPendingUpdate.store (bAvailable ? 1 : 2);
   }

   void onUpdaterFailed () override
   {
      m_nPendingUpdate.store (3);
   }

   void ProcessPendingUpdate ()
   {
      int nPending = m_nPendingUpdate.exchange (0);

      if (nPending != 0)
      {
         SDL_PumpEvents ();
         SDL_Delay (50);

         IUPDATER::ePROMPT eResult = IUPDATER::kPROMPT_CANCEL;

         if (nPending == 1)
         {
            std::string sMsg   = "An update is available.";
            std::string sTitle = PRODUCT_NAME;
            eResult = onUpdaterPrompt (sMsg, sTitle);
         }
         else
         {
            bool bFailed = (nPending == 3);
            bool bOk = SDL_ShowSimpleMessageBox (bFailed ? SDL_MESSAGEBOX_WARNING : SDL_MESSAGEBOX_INFORMATION, PRODUCT_NAME, bFailed ? "Could not check for updates. Please try again later." : "No Update Available", static_cast<SDL_Window*> (m_pAppFrame_Active ? m_pAppFrame_Active->NativeWindow () : nullptr));
            if (!bOk)
               m_pApp->Logger ()->Log (LOGGER::kLOGLEVEL_Error, "Updater", std::string ("SDL_ShowSimpleMessageBox failed: ") + SDL_GetError ());
         }

         if (eResult == IUPDATER::kPROMPT_YES)
         {
            m_pApp->ApplyUpdate ();
            Window_OnExit ();
         }
         else if (eResult == IUPDATER::kPROMPT_NO)
         {
            m_pApp->SkipUpdate ();
         }
      }
   }

   IUPDATER::ePROMPT onUpdaterPrompt (std::string& sMsg, std::string& sTitle) override
   {
      SDL_MessageBoxButtonData aButtons[3] = {
         { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, ePROMPT::kPROMPT_YES,     "Install" },
         { 0,                                       ePROMPT::kPROMPT_NO,      "Skip"    },
         { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, ePROMPT::kPROMPT_CANCEL,  "Later"   },
      };
      SDL_MessageBoxData data = {};
      data.flags = SDL_MESSAGEBOX_INFORMATION;
      data.window = static_cast<SDL_Window*> (m_pAppFrame_Active ? m_pAppFrame_Active->NativeWindow () : nullptr);
      data.title = sTitle.c_str ();
      data.message = sMsg.c_str ();
      data.numbuttons = 3;
      data.buttons = aButtons;

      int nChoice = 0;
      if (SDL_ShowMessageBox (&data, &nChoice) == false)
      {
         nChoice = IUPDATER::ePROMPT::kPROMPT_CANCEL;
      }

      return (IUPDATER::ePROMPT)nChoice;
   }

public:
   APP*                       m_pApp;

   SNEEZE::ENGINE*            m_pSneeze;
   UPDATER_NATIVE*            m_pUpdater;
   std::vector<APPFRAME*>     m_apAppFrame;
   APPFRAME*                  m_pAppFrame_Active;
   APPFRAME*                  m_pAppFrame_ActiveLast;
   bool                       m_bQuit;
   bool                       m_bUserExit;
   std::atomic<int>           m_nPendingUpdate;   // 0 none, 1 available, 2 no-update, 3 failed
   int                        m_nReleaseNotesDeferFrames;
};

APPSDL* APPSDL::GetInstance ()
{
   static APPSDL instance;
   return &instance;
}

APPSDL::APPSDL () :
   APP (GetAppDataDir (), new ILOGGER_NATIVE (true)),
   m_pImpl (new Impl (this))
{
}

APPSDL::~APPSDL ()
{
   delete m_pImpl;
   m_pImpl = nullptr;

   DestroyLogger ();
}

int APPSDL::Run ()
{
   return m_pImpl->Run ();
}

bool APPSDL::MovementKeysSuppressed () const
{
   bool bResult = false;

   if (m_pImpl->m_pAppFrame_Active)
      bResult = static_cast<APPFRAME_SDL*> (m_pImpl->m_pAppFrame_Active)->MovementKeysSuppressed ();

   return bResult;
}

#ifdef __ANDROID__
void* APPSDL::XrAndroidVm () const
{
   JavaVM* pVm = nullptr;
   JNIEnv* env = static_cast<JNIEnv*> (SDL_GetAndroidJNIEnv ());

   if (env)
      env->GetJavaVM (&pVm);

   return pVm;
}

void* APPSDL::XrAndroidActivity () const
{
   static jobject s_pActivity = nullptr;

   if (!s_pActivity)
   {
      JNIEnv* env = static_cast<JNIEnv*> (SDL_GetAndroidJNIEnv ());
      jobject pLocal = static_cast<jobject> (SDL_GetAndroidActivity ());

      if (env  &&  pLocal)
      {
         s_pActivity = env->NewGlobalRef (pLocal);
         env->DeleteLocalRef (pLocal);
      }
   }

   return s_pActivity;
}
#endif