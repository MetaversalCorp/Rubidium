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

#include "Canvas.h"

using namespace RUBIDIUM;

CANVAS::CANVAS (LOGGER* pLogger, std::string sName) :
   nMouseX (0), nMouseY (0),
   nMouseDX (0), nMouseDY (0),
   m_sName (std::move (sName)),
   bMouseLeft (false), bMouseRight (false),
   dScrollY (0.0f),
   bKeyPlus (false), bKeyMinus (false), bKeySlash (false),
   bKeyA (false), bKeyS (false), bKeyD (false), bKeyW (false),
   bKeyQ (false), bKeyE (false),
   bKeyLeft (false), bKeyRight (false), bKeyUp (false), bKeyDown (false),
   bKeyStar (false),
   bKeyCtrl (false), bKeyShift (false),
   m_pWindow (nullptr),
   m_pSDLRenderer (nullptr),
   m_pTexture (nullptr),
   m_nWidth (0), m_nHeight (0),
   m_pLogger (pLogger),
   m_bOwnsWindow (false),
   m_nWidth_Pending (0), m_nHeight_Pending (0),
   m_nChildX (0), m_nChildY (0), m_nChildW (-1), m_nChildH (-1),
   m_bPrevPlus (false), m_bPrevMinus (false), m_bPrevSlash (false), m_bPrevStar (false),
   m_bPrevLeft (false),
   m_dScrollY_Zoom (0.0f),
   m_bMouseStale (false),
   m_bTyping (false),
   m_apCursor {},
   m_pCursor (nullptr)
#ifdef TEMPORARY_DIGIT_KEYS
   , m_nDigitsPrev (0)
   , m_nKeyPrev (0)
#endif
{
}

bool CANVAS::Initialize (void* pParentHandle, int nWidth, int nHeight)
{
   bool bResult = false;

   m_nWidth  = m_nWidth_Pending  = nWidth;
   m_nHeight = m_nHeight_Pending = nHeight;

   return bResult;
}

CANVAS::~CANVAS ()
{
   APPNATIVE::GetInstance ()->SDLWindow_Unregister (this);

   for (SDL_Cursor* pCursor : m_apCursor)
   {
      if (pCursor)
         SDL_DestroyCursor (pCursor);
   }

   if (m_pTexture)
   {
      SDL_DestroyTexture (m_pTexture);
      m_pTexture = nullptr;
   }
   if (m_pSDLRenderer)
   {
      SDL_DestroyRenderer (m_pSDLRenderer);
      m_pSDLRenderer = nullptr;
   }
   if (m_pWindow  &&  m_bOwnsWindow)
   {
      SDL_DestroyWindow (m_pWindow);
   }
   m_pWindow = nullptr;
}

bool CANVAS::CreatePresentation ()
{
   bool bResult = false;

   if (!m_pWindow)
   {
   }
   else if (m_pSDLRenderer)
   {
      bResult = true;
   }
   else
   {
      m_pSDLRenderer = SDL_CreateRenderer (m_pWindow, nullptr);
      if (m_pSDLRenderer)
      {
         SDL_SetRenderVSync (m_pSDLRenderer, 0);

         m_pTexture = SDL_CreateTexture (m_pSDLRenderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, m_nWidth, m_nHeight);
         if (m_pTexture)
         {
            bResult = true;
         }
         else
         {
            m_pLogger->Log (LOGGER::kLOGLEVEL_Error, "CANVAS", std::string ("SDL_CreateTexture failed: ") + SDL_GetError ());
            SDL_DestroyRenderer (m_pSDLRenderer);
            m_pSDLRenderer = nullptr;
         }
      }
      else m_pLogger->Log (LOGGER::kLOGLEVEL_Error, "CANVAS", std::string ("SDL_CreateRenderer failed: ") + SDL_GetError ());
   }

   return bResult;
}

/*
#elif defined(__ANDROID__)       SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER
#elif defined(RUBIDIUM_IOS)       SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER
#elif defined(__APPLE__)         SDL_PROP_WINDOW_COCOA_WINDOW_POINTER
*/
void* CANVAS::NativeWindowHandle () const
{
   void* pResult = nullptr;

   if (m_pWindow)
   {
      SDL_PropertiesID nProps = SDL_GetWindowProperties (m_pWindow);

      pResult = SDL_GetPointerProperty (nProps, m_sName.c_str (), nullptr);

      if (pResult == nullptr && m_sName.compare (SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER) == 0)
      {
         Uint64 nX11 = SDL_GetNumberProperty (nProps, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
         pResult = reinterpret_cast<void*> (static_cast<uintptr_t> (nX11));
      }
   }

   return pResult;
}

void CANVAS::HandleEvent (SDL_Event& Event)
{
   switch (Event.type)
   {
      case SDL_EVENT_MOUSE_MOTION:
         nMouseX  = static_cast<int> (Event.motion.x);
         nMouseY  = static_cast<int> (Event.motion.y);
         if (m_bMouseStale)
         {
            nMouseDX = 0;
            nMouseDY = 0;
            m_bMouseStale = false;
         }
         else
         {
            nMouseDX = static_cast<int> (Event.motion.xrel);
            nMouseDY = static_cast<int> (Event.motion.yrel);
         }
         break;

      case SDL_EVENT_MOUSE_BUTTON_DOWN:
         nMouseX = static_cast<int> (Event.button.x);
         nMouseY = static_cast<int> (Event.button.y);
         if (Event.button.button == SDL_BUTTON_LEFT)  bMouseLeft = true;
         if (Event.button.button == SDL_BUTTON_RIGHT) bMouseRight = true;
         m_bMouseStale = true;
         break;

      case SDL_EVENT_MOUSE_BUTTON_UP:
         nMouseX = static_cast<int> (Event.button.x);
         nMouseY = static_cast<int> (Event.button.y);
         if (Event.button.button == SDL_BUTTON_LEFT)  bMouseLeft = false;
         if (Event.button.button == SDL_BUTTON_RIGHT) bMouseRight = false;
         break;

      case SDL_EVENT_MOUSE_WHEEL:
         nMouseX  = static_cast<int> (Event.wheel.mouse_x);
         nMouseY  = static_cast<int> (Event.wheel.mouse_y);
         dScrollY = Event.wheel.y;
         break;

      case SDL_EVENT_KEY_DOWN:
      case SDL_EVENT_KEY_UP:
         ApplyMovementKeyEvent (Event);
         break;

      case SDL_EVENT_WINDOW_EXPOSED:
         // When the embedded child is re-exposed (restore from minimize, leave
         // fullscreen, uncover), SDL may have re-applied its stale position. A
         // non-live-resize expose (data1 == 0) re-asserts the docked geometry;
         // this fires correlated with SDL's own move, so it wins the race that a
         // host-window-driven relayout can lose. Live-resize exposes (data1 == 1)
         // are already handled by the manager's RESIZED relayout.
         if (Event.window.data1 == 0)
            ApplyChildGeometry ();
         break;

      default:
         break;
   }
}

void CANVAS::ApplyMovementKeyEvent (SDL_Event& Event)
{
   bool bDown = (Event.type == SDL_EVENT_KEY_DOWN);

   if (Event.key.key == SDLK_EQUALS  ||  Event.key.key == SDLK_KP_PLUS)     bKeyPlus  = bDown;
   if (Event.key.key == SDLK_MINUS   ||  Event.key.key == SDLK_KP_MINUS)    bKeyMinus = bDown;
   if (Event.key.key == SDLK_SLASH   ||  Event.key.key == SDLK_KP_DIVIDE)   bKeySlash = bDown;
   if (Event.key.key == SDLK_A)      bKeyA     = bDown;
   if (Event.key.key == SDLK_S)      bKeyS     = bDown;
   if (Event.key.key == SDLK_D)      bKeyD     = bDown;
   if (Event.key.key == SDLK_W)      bKeyW     = bDown;
   if (Event.key.key == SDLK_Q)      bKeyQ     = bDown;
   if (Event.key.key == SDLK_E)      bKeyE     = bDown;
   if (Event.key.key == SDLK_LEFT)   bKeyLeft  = bDown;
   if (Event.key.key == SDLK_RIGHT)  bKeyRight = bDown;
   if (Event.key.key == SDLK_UP)     bKeyUp    = bDown;
   if (Event.key.key == SDLK_DOWN)   bKeyDown  = bDown;
   if (Event.key.key == SDLK_ASTERISK  ||  Event.key.key == SDLK_KP_MULTIPLY)  bKeyStar  = bDown;
   if (Event.key.key == SDLK_LCTRL  ||  Event.key.key == SDLK_RCTRL)       bKeyCtrl  = bDown;
   if (Event.key.key == SDLK_LSHIFT ||  Event.key.key == SDLK_RSHIFT)      bKeyShift = bDown;
}

bool CANVAS::Type (SNEEZE::VIEWPORT* pViewport, const SNEEZE::KEYSTROKE& Keystroke)
{
   bool bResult = pViewport->Input_Keystroke (Keystroke);

   if (bResult)
      m_bTyping = true;

   return bResult;
}

bool CANVAS::Paste (SNEEZE::VIEWPORT* pViewport)
{
   bool bResult = pViewport->IsKeyboard ();

   if (bResult)
   {
      char* szText = SDL_GetClipboardText ();

      if (szText)
      {
         SNEEZE::KEYSTROKE Keystroke;

         Keystroke.sText = szText;
         SDL_free (szText);

         if (!Keystroke.sText.empty ())
            Type (pViewport, Keystroke);
      }
   }

   return bResult;
}

bool CANVAS::Typing (SNEEZE::VIEWPORT* pViewport, SDL_Event& Event)
{
   bool              bResult = false;
   bool              bPaste  = false;
   SNEEZE::KEYSTROKE Keystroke;

   if (Event.type == SDL_EVENT_TEXT_INPUT)
   {
      if (Event.text.text)
         Keystroke.sText = Event.text.text;
   }
   else if (Event.type == SDL_EVENT_KEY_DOWN  &&  (Event.key.mod & SDL_KMOD_ALT) == 0)
   {
      Keystroke.bShift = (Event.key.mod & SDL_KMOD_SHIFT) != 0;
      Keystroke.bCtrl  = (Event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI)) != 0;

      switch (Event.key.key)
      {
         case SDLK_LEFT:       Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_LEFT;       break;
         case SDLK_RIGHT:      Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_RIGHT;      break;
         case SDLK_UP:         Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_UP;         break;
         case SDLK_DOWN:       Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_DOWN;       break;
         case SDLK_HOME:       Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_HOME;       break;
         case SDLK_END:        Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_END;        break;
         case SDLK_PAGEUP:     Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_PAGEUP;     break;
         case SDLK_PAGEDOWN:   Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_PAGEDOWN;   break;
         case SDLK_BACKSPACE:  Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_BACK;       break;
         case SDLK_RETURN:
         case SDLK_KP_ENTER:   Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_RETURN;     break;
         case SDLK_TAB:        Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_TAB;        break;
         case SDLK_ESCAPE:
         case SDLK_AC_BACK:    Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_ESCAPE;     break;

         case SDLK_A:          if (Keystroke.bCtrl)  Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_A;   break;
         case SDLK_C:          if (Keystroke.bCtrl)  Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_C;   break;
         case SDLK_X:          if (Keystroke.bCtrl)  Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_X;   break;
         case SDLK_V:          bPaste = Keystroke.bCtrl;                                           break;

         case SDLK_DELETE:
            Keystroke.eKey  = Keystroke.bShift ? SNEEZE::KEYSTROKE::kKEY_X : SNEEZE::KEYSTROKE::kKEY_DELETE;
            Keystroke.bCtrl = Keystroke.bCtrl  ||  Keystroke.bShift;
            break;

         case SDLK_INSERT:
            bPaste = Keystroke.bShift;

            if (Keystroke.bCtrl)
               Keystroke.eKey = SNEEZE::KEYSTROKE::kKEY_C;
            break;

         default:
            break;
      }
   }

   if (bPaste)
      bResult = Paste (pViewport);
   else if (Keystroke.eKey != SNEEZE::KEYSTROKE::kKEY_NONE  ||  !Keystroke.sText.empty ())
      bResult = Type (pViewport, Keystroke);

   return bResult;
}

void CANVAS::CursorShow (SNEEZE::eCURSOR eCursor)
{
   static const SDL_SystemCursor s_aeShape[] =
   {
      SDL_SYSTEM_CURSOR_DEFAULT,
      SDL_SYSTEM_CURSOR_POINTER,
      SDL_SYSTEM_CURSOR_TEXT,
      SDL_SYSTEM_CURSOR_MOVE,
      SDL_SYSTEM_CURSOR_CROSSHAIR,
      SDL_SYSTEM_CURSOR_EW_RESIZE,
      SDL_SYSTEM_CURSOR_NS_RESIZE,
      SDL_SYSTEM_CURSOR_NWSE_RESIZE,
      SDL_SYSTEM_CURSOR_WAIT,
      SDL_SYSTEM_CURSOR_NOT_ALLOWED,
   };

   bool bOver = m_pWindow  &&  SDL_GetMouseFocus () == m_pWindow;

   // Where the canvas is part of the chrome's window, the chrome is above it.
   if (bOver  &&  !m_bOwnsWindow  &&  m_nChildW >= 0)
   {
      float fX = 0.0f;
      float fY = 0.0f;

      SDL_GetMouseState (&fX, &fY);

      bOver = (fY >= static_cast<float> (m_nChildY));
   }

   if (bOver)
   {
      if (!m_apCursor[eCursor])
         m_apCursor[eCursor] = SDL_CreateSystemCursor (s_aeShape[eCursor]);

      m_pCursor = m_apCursor[eCursor];

      if (m_pCursor  &&  SDL_GetCursor () != m_pCursor)
         SDL_SetCursor (m_pCursor);
   }
   else if (m_pCursor)
   {
      // Another window may have set its own by now.
      if (SDL_GetCursor () == m_pCursor)
         SDL_SetCursor (SDL_GetDefaultCursor ());

      m_pCursor = nullptr;
   }
}

static bool Keys_Down ()
{
   bool bResult = false;

#ifdef _WIN32
   for (int nKey = VK_BACK; nKey <= VK_OEM_8  &&  !bResult; nKey++)
      bResult = (GetAsyncKeyState (nKey) & 0x8000) != 0;
#else
   int         nCount = 0;
   const bool* aKeys  = SDL_GetKeyboardState (&nCount);

   for (int nKey = 0; nKey < nCount  &&  !bResult; nKey++)
      bResult = aKeys[nKey];
#endif

   return bResult;
}

// The multiplier (zoom or movement speed) nStep notches on from fScale. A
// value between notches first lands on the nearest notch in the direction of
// the step.
static float Notch_Step (float fScale, int nStep)
{
   double dNotch = std::log10 (static_cast<double> (fScale)) * APP::kNotchPerDecade;
   double dNext  = (nStep > 0) ? std::floor (dNotch + 1.0e-3) + nStep : std::ceil (dNotch - 1.0e-3) + nStep;

   return static_cast<float> (std::pow (10.0, dNext / APP::kNotchPerDecade));
}

#ifdef TEMPORARY_DIGIT_KEYS
// Letters are ASCII uppercase. Other bare keys are the unshifted ASCII
// character (space 32, enter 13, escape 27). Codes 0..9 are never queued:
// only the digit poll below may produce them. Tab and backspace are not
// forwarded. bChord is true while Ctrl, Alt, or the Windows key is held, so
// those chords are not also keys.
static int BareKeysDown (bool bCaptureKeys, bool bKeyCtrl, unsigned* aDown, int nCap, bool& bChord)
{
   int nDown = 0;
   bChord = false;

   if (!bCaptureKeys || nCap <= 0)
      return 0;

   auto Note = [&] (unsigned nCode)
   {
      for (int i = 0; i < nDown; i++)
         if (aDown[i] == nCode)
            return;

      if (nDown < nCap)
         aDown[nDown++] = nCode;
   };

#ifdef _WIN32
   for (int nLetter = 0; nLetter < 26; nLetter++)
      if ((GetAsyncKeyState ('A' + nLetter) & 0x8000) != 0)
         Note ((unsigned) ('A' + nLetter));

   static const struct { int nVk; unsigned nCode; } aBare[] =
   {
      { VK_SPACE,      ' '  },
      { VK_RETURN,     '\r' },
      { VK_ESCAPE,      27  },
      { VK_OEM_MINUS,  '-'  },
      { VK_OEM_PLUS,   '='  },
      { VK_OEM_COMMA,  ','  },
      { VK_OEM_PERIOD, '.'  },
      { VK_OEM_1,      ';'  },
      { VK_OEM_2,      '/'  },
      { VK_OEM_3,      '`'  },
      { VK_OEM_4,      '['  },
      { VK_OEM_5,      '\\' },
      { VK_OEM_6,      ']'  },
      { VK_OEM_7,      '\'' },
   };

   for (const auto& Key : aBare)
      if ((GetAsyncKeyState (Key.nVk) & 0x8000) != 0)
         Note (Key.nCode);

   bChord = bKeyCtrl
      || ((GetAsyncKeyState (VK_MENU) & 0x8000) != 0)
      || ((GetAsyncKeyState (VK_LWIN) & 0x8000) != 0)
      || ((GetAsyncKeyState (VK_RWIN) & 0x8000) != 0);
#else
   const bool* aKeys = SDL_GetKeyboardState (nullptr);

   if (aKeys)
   {
      static_assert (SDL_SCANCODE_Z == SDL_SCANCODE_A + 25, "letter scancodes are contiguous");

      for (int nLetter = 0; nLetter < 26; nLetter++)
         if (aKeys[SDL_SCANCODE_A + nLetter])
            Note ((unsigned) ('A' + nLetter));

      static const struct { SDL_Scancode nScan; unsigned nCode; } aBare[] =
      {
         { SDL_SCANCODE_SPACE,        ' '  },
         { SDL_SCANCODE_RETURN,       '\r' },
         { SDL_SCANCODE_ESCAPE,        27  },
         { SDL_SCANCODE_MINUS,        '-'  },
         { SDL_SCANCODE_EQUALS,       '='  },
         { SDL_SCANCODE_COMMA,        ','  },
         { SDL_SCANCODE_PERIOD,       '.'  },
         { SDL_SCANCODE_SLASH,        '/'  },
         { SDL_SCANCODE_SEMICOLON,    ';'  },
         { SDL_SCANCODE_APOSTROPHE,   '\'' },
         { SDL_SCANCODE_LEFTBRACKET,  '['  },
         { SDL_SCANCODE_RIGHTBRACKET, ']'  },
         { SDL_SCANCODE_BACKSLASH,    '\\' },
         { SDL_SCANCODE_GRAVE,        '`'  },
      };

      for (const auto& Key : aBare)
         if (aKeys[Key.nScan])
            Note (Key.nCode);

      bChord = bKeyCtrl
         || aKeys[SDL_SCANCODE_LALT] || aKeys[SDL_SCANCODE_RALT]
         || aKeys[SDL_SCANCODE_LGUI] || aKeys[SDL_SCANCODE_RGUI];
   }
#endif

   return nDown;
}
#endif

void CANVAS::ProcessInput (SNEEZE::VIEWPORT* pViewport)
{
   // Continuous movement keys. On Win32 the canvas HWND is WS_EX_NOACTIVATE and
   // the frame is a native (non-SDL) window, so no SDL window holds keyboard
   // focus -- SDL_GetKeyboardState never sees A/S/D/W. Poll Win32 async key
   // state instead. On SDL platforms (Linux/macOS) poll SDL_GetKeyboardState
   // the same way -- the chrome window holds focus but SDL still tracks physical
   // key state application-wide. Both polls are session-wide, so require this
   // frame to be foreground (Win32) or an SDL window to hold keyboard focus.
   // Suppress while a text field is capturing input so the URL bar can type.
   bool  bCaptureKeys  = true;

#ifdef _WIN32
   {
      HWND hCanvas     = static_cast<HWND> (NativeWindowHandle ());
      HWND hRoot       = hCanvas ? GetAncestor (hCanvas, GA_ROOT) : nullptr;
      HWND hForeground = GetForegroundWindow ();

      if (hRoot  &&  (hForeground == hRoot  ||  IsChild (hRoot, hForeground)))
      {
         HWND hFocus = GetFocus ();
         if (hFocus)
         {
            wchar_t wszClass[64] = {};
            if (GetClassNameW (hFocus, wszClass, 64) > 0
                &&  _wcsicmp (wszClass, L"Edit") == 0)
               bCaptureKeys = false;
         }
      }
      else
      {
         bCaptureKeys = false;
      }
   }
#else
   if (!SDL_GetKeyboardFocus ()  ||  APPNATIVE::GetInstance ()->MovementKeysSuppressed ())
      bCaptureKeys = false;
#endif

   // A text field, in the HUD or on a panel in the scene, has the keys while it
   // has the focus.
   m_bTyping = pViewport->IsKeyboard ()  ||  (m_bTyping  &&  Keys_Down ());

   if (m_bTyping)
      bCaptureKeys = false;

   CursorShow (pViewport->Cursor ());

   if (bCaptureKeys)
   {
#ifdef _WIN32
      bKeyA     = (GetAsyncKeyState ('A') & 0x8000) != 0;
      bKeyS     = (GetAsyncKeyState ('S') & 0x8000) != 0;
      bKeyD     = (GetAsyncKeyState ('D') & 0x8000) != 0;
      bKeyW     = (GetAsyncKeyState ('W') & 0x8000) != 0;
      bKeyQ     = (GetAsyncKeyState ('Q') & 0x8000) != 0;
      bKeyE     = (GetAsyncKeyState ('E') & 0x8000) != 0;
      bKeyLeft  = (GetAsyncKeyState (VK_LEFT) & 0x8000) != 0;
      bKeyRight = (GetAsyncKeyState (VK_RIGHT) & 0x8000) != 0;
      bKeyUp    = (GetAsyncKeyState (VK_UP) & 0x8000) != 0;
      bKeyDown  = (GetAsyncKeyState (VK_DOWN) & 0x8000) != 0;
      bKeyCtrl  = (GetAsyncKeyState (VK_CONTROL) & 0x8000) != 0;
      bKeyShift = (GetAsyncKeyState (VK_SHIFT) & 0x8000) != 0;
      bKeyPlus  = ((GetAsyncKeyState (VK_OEM_PLUS)  & 0x8000) != 0)  ||  ((GetAsyncKeyState (VK_ADD)      & 0x8000) != 0);
      bKeyMinus = ((GetAsyncKeyState (VK_OEM_MINUS) & 0x8000) != 0)  ||  ((GetAsyncKeyState (VK_SUBTRACT) & 0x8000) != 0);
      bKeySlash = ((GetAsyncKeyState (VK_OEM_2)     & 0x8000) != 0)  ||  ((GetAsyncKeyState (VK_DIVIDE)   & 0x8000) != 0);

      // '*' is wherever the keyboard layout puts it (Shift+8 on US keys), or the
      // numeric keypad's.
      SHORT nScan_Star = VkKeyScanW (L'*');

      bKeyStar  = ((GetAsyncKeyState (VK_MULTIPLY) & 0x8000) != 0)  ||  (nScan_Star != -1  &&  (GetAsyncKeyState (LOBYTE (nScan_Star)) & 0x8000) != 0  &&  ((HIBYTE (nScan_Star) & 1) == 0  ||  bKeyShift));
#else
      const bool* aKeys = SDL_GetKeyboardState (nullptr);

      bKeyA     = aKeys[SDL_SCANCODE_A];
      bKeyS     = aKeys[SDL_SCANCODE_S];
      bKeyD     = aKeys[SDL_SCANCODE_D];
      bKeyW     = aKeys[SDL_SCANCODE_W];
      bKeyQ     = aKeys[SDL_SCANCODE_Q];
      bKeyE     = aKeys[SDL_SCANCODE_E];
      bKeyLeft  = aKeys[SDL_SCANCODE_LEFT];
      bKeyRight = aKeys[SDL_SCANCODE_RIGHT];
      bKeyUp    = aKeys[SDL_SCANCODE_UP];
      bKeyDown  = aKeys[SDL_SCANCODE_DOWN];
      bKeyCtrl  = aKeys[SDL_SCANCODE_LCTRL]  ||  aKeys[SDL_SCANCODE_RCTRL];
      bKeyShift = aKeys[SDL_SCANCODE_LSHIFT] ||  aKeys[SDL_SCANCODE_RSHIFT];
      bKeyPlus  = aKeys[SDL_SCANCODE_EQUALS]  ||  aKeys[SDL_SCANCODE_KP_PLUS];
      bKeyMinus = aKeys[SDL_SCANCODE_MINUS]   ||  aKeys[SDL_SCANCODE_KP_MINUS];
      bKeySlash = aKeys[SDL_SCANCODE_SLASH]   ||  aKeys[SDL_SCANCODE_KP_DIVIDE];

      // '*' is wherever the keyboard layout puts it (Shift+8 on US keys), or the
      // numeric keypad's.
      SDL_Keymod   nMod_Star  = SDL_KMOD_NONE;
      SDL_Scancode nScan_Star = SDL_GetScancodeFromKey (SDLK_ASTERISK, &nMod_Star);

      bKeyStar  = aKeys[SDL_SCANCODE_KP_MULTIPLY]  ||  (nScan_Star != SDL_SCANCODE_UNKNOWN  &&  aKeys[nScan_Star]  &&  ((nMod_Star & SDL_KMOD_SHIFT) == 0  ||  bKeyShift));
#endif
   }
   else
   {
      bKeyA     = false;
      bKeyS     = false;
      bKeyD     = false;
      bKeyW     = false;
      bKeyQ     = false;
      bKeyE     = false;
      bKeyLeft  = false;
      bKeyRight = false;
      bKeyUp    = false;
      bKeyDown  = false;
      bKeyCtrl  = false;
      bKeyShift = false;
      bKeyPlus  = false;
      bKeyMinus = false;
      bKeySlash = false;
      bKeyStar  = false;
   }

   // Movement speed: '+' steps the WASD travel distance up one notch, '-' down,
   // '/' resets to the default. The speed lives in settings (shared with the
   // Settings Speed slider) and is pushed to the engine every frame. With
   // Ctrl, '+' and '-' step the tab's zoom one notch in and out, '*' returns
   // it to 1x, and the wheel zooms a notch per wheel notch instead of gliding
   // the eye. Rising-edge latched so a held key advances one notch per press.
   APP* pApp = APPNATIVE::GetInstance ();

   if (bKeyCtrl)
   {
      if (bKeyPlus   &&  !m_bPrevPlus)   pViewport->Zoom (Notch_Step (pViewport->Zoom (),  1));
      if (bKeyMinus  &&  !m_bPrevMinus)  pViewport->Zoom (Notch_Step (pViewport->Zoom (), -1));
      if (bKeyStar   &&  !m_bPrevStar)   pViewport->Zoom (1.0f);

      m_dScrollY_Zoom += dScrollY;
      dScrollY         = 0.0f;

      while (m_dScrollY_Zoom >= 1.0f)
      {
         pViewport->Zoom (Notch_Step (pViewport->Zoom (), 1));
         m_dScrollY_Zoom -= 1.0f;
      }

      while (m_dScrollY_Zoom <= -1.0f)
      {
         pViewport->Zoom (Notch_Step (pViewport->Zoom (), -1));
         m_dScrollY_Zoom += 1.0f;
      }
   }
   else
   {
      if (bKeyPlus   &&  !m_bPrevPlus)   pApp->MovementScale (Notch_Step (pApp->MovementScale (),  1));
      if (bKeyMinus  &&  !m_bPrevMinus)  pApp->MovementScale (Notch_Step (pApp->MovementScale (), -1));
      if (bKeySlash  &&  !m_bPrevSlash)  pApp->MovementScale (APP::kMovementScaleDefault);

      m_dScrollY_Zoom = 0.0f;
   }

   m_bPrevPlus  = bKeyPlus;
   m_bPrevMinus = bKeyMinus;
   m_bPrevSlash = bKeySlash;
   m_bPrevStar  = bKeyStar;

   pViewport->Input_Mouse     (nMouseX, nMouseY, nMouseDX, nMouseDY, dScrollY, bMouseLeft, bMouseRight);
   pViewport->Input_Key       (bKeyPlus, bKeyMinus, bKeyA, bKeyS, bKeyD, bKeyW, bKeyQ, bKeyE, bKeyLeft, bKeyRight, bKeyUp, bKeyDown, bKeyShift);
   pViewport->Input_MoveScale (pApp->MovementScale ());
   pViewport->DisplayScale    (DisplayScale ());

   // Left-button edges become one world ray. Move, press, and release all
   // share it; the engine hits panels and the orbit camera keeps the rest.
   {
      bool bDown = bMouseLeft  &&  !m_bPrevLeft;
      bool bUp   = !bMouseLeft  &&  m_bPrevLeft;
      bool bMoved = (nMouseDX != 0  ||  nMouseDY != 0);
      m_bPrevLeft = bMouseLeft;

      if (bDown  ||  bUp  ||  bMoved)
      {
         ECLIPS3::DPOINT3  dp3Origin;
         ECLIPS3::DVECTOR3 dv3Direction;

         if (pViewport->Ray_From_Pointer (nMouseX, nMouseY, dp3Origin, dv3Direction))
         {
            if (bDown)
               pViewport->Input_Ray (dp3Origin, dv3Direction, SNEEZE::VIEWPORT::kRAY_DOWN);

            if (bUp)
               pViewport->Input_Ray (dp3Origin, dv3Direction, SNEEZE::VIEWPORT::kRAY_UP);

            if (!bDown  &&  !bUp)
               pViewport->Input_Ray (dp3Origin, dv3Direction, SNEEZE::VIEWPORT::kRAY_MOVE);
         }
      }
   }

#ifdef TEMPORARY_DIGIT_KEYS
   unsigned nDigits = 0;

   if (bCaptureKeys)
   {
#ifdef _WIN32
      for (int nDigit = 0; nDigit <= 9; nDigit++)
      {
         if (((GetAsyncKeyState ('0' + nDigit) & 0x8000) != 0)
             ||  ((GetAsyncKeyState (VK_NUMPAD0 + nDigit) & 0x8000) != 0))
            nDigits |= (1u << nDigit);
      }
#else
      if (!APPNATIVE::GetInstance ()->MovementKeysSuppressed ())
      {
         const bool* aKeys = SDL_GetKeyboardState (nullptr);
         static const SDL_Scancode aMain[10] =
         {
            SDL_SCANCODE_0, SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3, SDL_SCANCODE_4,
            SDL_SCANCODE_5, SDL_SCANCODE_6, SDL_SCANCODE_7, SDL_SCANCODE_8, SDL_SCANCODE_9
         };
         static const SDL_Scancode aPad[10] =
         {
            SDL_SCANCODE_KP_0, SDL_SCANCODE_KP_1, SDL_SCANCODE_KP_2, SDL_SCANCODE_KP_3, SDL_SCANCODE_KP_4,
            SDL_SCANCODE_KP_5, SDL_SCANCODE_KP_6, SDL_SCANCODE_KP_7, SDL_SCANCODE_KP_8, SDL_SCANCODE_KP_9
         };

         for (int nDigit = 0; nDigit <= 9; nDigit++)
         {
            if (aKeys[aMain[nDigit]]  ||  aKeys[aPad[nDigit]])
               nDigits |= (1u << nDigit);
         }
      }
#endif
   }

   unsigned nPressed = nDigits & ~m_nDigitsPrev;
   m_nDigitsPrev = nDigits;

   // A Ctrl chord is not a digit (Ctrl+Shift+8 is the zoom reset on US keys).
   if (nPressed  &&  !bKeyCtrl)
      pViewport->Input_Digit (nPressed);

   unsigned aDown[32];
   bool bChord = false;
   int nDown = BareKeysDown (bCaptureKeys, bKeyCtrl, aDown, 32, bChord);

   for (int i = 0; i < nDown; i++)
   {
      bool bWas = false;

      for (int j = 0; j < m_nKeyPrev; j++)
         if (m_aKeyPrev[j] == aDown[i])
            bWas = true;

      if (!bWas && !bChord)
         pViewport->Input_KeyEdge (aDown[i]);
   }

   m_nKeyPrev = nDown;

   for (int i = 0; i < nDown; i++)
      m_aKeyPrev[i] = aDown[i];
#endif

   nMouseDX = 0;
   nMouseDY = 0;
   dScrollY = 0.0f;
}

void CANVAS::Present (const uint32_t* pPixels, int nWidth, int nHeight)
{
   std::lock_guard<std::mutex> guard (m_textureMutex);

   if (m_pTexture  &&  pPixels  &&  nWidth == m_nWidth  &&  nHeight == m_nHeight)
   {
      SDL_UpdateTexture (m_pTexture, nullptr, pPixels, nWidth * sizeof (uint32_t));
      SDL_RenderClear (m_pSDLRenderer);
      SDL_RenderTexture (m_pSDLRenderer, m_pTexture, nullptr, nullptr);

      if (m_fnOverlay)
         m_fnOverlay (m_pSDLRenderer);

      SDL_RenderPresent (m_pSDLRenderer);
   }
}

void CANVAS::SetOverlay (std::function<void(SDL_Renderer*)> fn)
{
   std::lock_guard<std::mutex> guard (m_textureMutex);
   m_fnOverlay = std::move (fn);
}

void CANVAS::Resize (int nWidth, int nHeight)
{
   std::lock_guard<std::mutex> guard(m_textureMutex);

   if (nWidth > 0  &&  nHeight > 0)
   {
      m_nWidth_Pending  = nWidth;
      m_nHeight_Pending = nHeight;
   }
}

float CANVAS::DisplayScale ()
{
   float fResult = 0.0f;

#ifdef _WIN32
   HWND hCanvas = static_cast<HWND> (NativeWindowHandle ());

   if (hCanvas)
      fResult = static_cast<float> (GetDpiForWindow (hCanvas)) / USER_DEFAULT_SCREEN_DPI;
#else
   if (m_pWindow)
      fResult = SDL_GetWindowDisplayScale (m_pWindow);
#endif

   return fResult;
}

bool CANVAS::FrameSize (int& nWidth, int& nHeight)
{
   bool bResult = false;

   {
      std::lock_guard<std::mutex> guard (m_textureMutex);

      if (nWidth != m_nWidth_Pending  ||  nHeight != m_nHeight_Pending)
      {
         nWidth  = m_nWidth  = m_nWidth_Pending;
         nHeight = m_nHeight = m_nHeight_Pending;

         if (m_pTexture)
         {
            SDL_DestroyTexture (m_pTexture);
            m_pTexture = nullptr;
         }
   
         if (m_pSDLRenderer)
            m_pTexture = SDL_CreateTexture (m_pSDLRenderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, m_nWidth, m_nHeight);

         bResult = true;
      }
   }

#if !defined(RUBIDIUM_PLATFORM_MACOS)
   // macOS docks the child on the main thread in ApplyChildGeometry.
   // SDL_SetWindowSize here runs on the compositor thread and AppKit
   // setFrame:display: from that thread leaves the Metal layer blank.
   if (bResult  &&  m_pWindow)
      SDL_SetWindowSize (m_pWindow, m_nWidth, m_nHeight);
#endif

   return bResult;
}

void CANVAS::SetChildGeometry (int nX, int nY, int nWidth, int nHeight)
{
   if (nWidth > 0  &&  nHeight > 0)
   {
      m_nChildX = nX;
      m_nChildY = nY;
      m_nChildW = nWidth;
      m_nChildH = nHeight;

      ApplyChildGeometry ();
   }

   Resize (nWidth, nHeight);
}

void CANVAS::ApplyChildGeometry ()
{
}

void CANVAS::RaiseChild ()
{
}

SDL_WindowID CANVAS::SDLWindowID () const
{
   return m_pWindow ? SDL_GetWindowID (m_pWindow) : 0;
}

SDL_Renderer* CANVAS::Renderer () const
{
   return m_pSDLRenderer;
}

/*
Initialize ()
{
   m_pWindow = static_cast<SDL_Window*> (pParentHandle);
   m_bOwnsWindow = false;
   if (m_pWindow)
   {
      APPNATIVE::GetInstance ()->SDLWindow_Register (this);
      bResult = true;
   }
   else m_pLogger->Log (LOGGER::kLOGLEVEL_Error, "CANVAS", "No parent window provided");
}
*/