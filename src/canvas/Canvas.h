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

#ifndef RUBIDIUM_CANVAS_CANVAS_H
#define RUBIDIUM_CANVAS_CANVAS_H

// REMOVE THIS -- temporary digit-key Notify (VIEWPORT method 60).
#ifndef TEMPORARY_DIGIT_KEYS
#define TEMPORARY_DIGIT_KEYS
#endif

namespace RUBIDIUM {

class CANVAS : public ISDLWINDOW
{
public:
   CANVAS (LOGGER* pLogger, std::string sName);
   ~CANVAS ();

   virtual bool Initialize (void* pParentHandle, int nWidth, int nHeight);

   virtual void SetVisible (bool bVisible) = 0;

   // Create the SDL_Renderer + Texture for CPU-pixel blitting. Only needed
   // when the app-level renderer does NOT render directly to the window; see
   // RENDERER::IsRenderingToNativeSurface().
   bool CreatePresentation ();

   // Overlay hook: invoked between the framebuffer blit and SDL_RenderPresent
   // in Present(). Lets UI layers (URL bar etc.) draw on top of the engine
   // framebuffer without owning their own window or renderer.
   void SetOverlay (std::function<void(SDL_Renderer*)> fn);

   // Accessor for layers that need to construct SDL-backed render interfaces
   // (e.g. RmlUi's RenderInterface_SDL) before the first Present().
   SDL_Renderer* Renderer () const;

   // Returns a platform-native window handle extracted from the SDL_Window:
   //   Win32   : HWND
   //   Android : ANativeWindow*
   //   iOS     : UIView* (suitable for CAMetalLayer)
   //   macOS   : NSWindow*
   //   Wayland : wl_surface*
   //   X11     : Window (as void*)
   // Intended to be passed to RENDERER::SetNativeWindow() before its
   // Initialize() so it can opt into direct-to-window rendering.
   void* NativeWindowHandle () const;

   // Position + size the canvas surface inside its parent. On Linux the canvas
   // owns an X11 child window reparented under the chrome frame, so this moves
   // and resizes it (XMoveResizeWindow) to dock below the chrome strip. On
   // platforms that reuse the host window directly it just forwards the size.
   void SetChildGeometry (int nX, int nY, int nWidth, int nHeight);

   // Re-assert z-order above sibling content (RmlUi repaints the parent each
   // frame and can bury an embedded native child on Windows).
   virtual    void RaiseChild ();

   void ProcessInput (SNEEZE::VIEWPORT* pViewport);

   // Update movement-key state from a KEY_DOWN/KEY_UP event. Called from the
   // app event loop for every key event (regardless of which SDL window owns
   // keyboard focus) as well as from HandleEvent when the canvas receives keys.
   void ApplyMovementKeyEvent (SDL_Event& Event);

   // Send a key or text to the field that has the keyboard, if one has. True
   // when it was taken, and is nobody else's. Paste sends what the clipboard
   // holds. Typing works out which of these an SDL event is.
   bool Type   (SNEEZE::VIEWPORT* pViewport, const SNEEZE::KEYSTROKE& Keystroke);
   bool Paste  (SNEEZE::VIEWPORT* pViewport);
   bool Typing (SNEEZE::VIEWPORT* pViewport, SDL_Event& Event);

   void Present (const uint32_t* pPixels, int nWidth, int nHeight);
   void Resize (int nWidth, int nHeight);
   bool FrameSize (int& nWidth, int& nHeight);

   // The window's own scale, 1 at 96 dots an inch, or 0 with no window.
   float DisplayScale ();

   // ISDLWINDOW
   SDL_WindowID SDLWindowID () const override;
   void         HandleEvent (SDL_Event& Event) override;

   // Input state (updated by HandleEvent)
   int   nMouseX;
   int   nMouseY;
   int   nMouseDX;
   int   nMouseDY;
   bool  bMouseLeft;
   bool  bMouseRight;
   float dScrollY;
   bool  bKeyPlus;
   bool  bKeyMinus;
   bool  bKeySlash;
   bool  bKeyA;
   bool  bKeyS;
   bool  bKeyD;
   bool  bKeyW;
   bool  bKeyQ;
   bool  bKeyE;
   bool  bKeyLeft;
   bool  bKeyRight;
   bool  bKeyUp;
   bool  bKeyDown;
   bool  bKeyStar;
   bool  bKeyCtrl;
   bool  bKeyShift;

protected:
   SDL_Window*    m_pWindow;
   bool           m_bOwnsWindow;
   LOGGER*        m_pLogger;

   // Last docked child geometry (Linux embedded window). Re-asserted whenever
   // the child is re-exposed so SDL / the WM can't leave it off-origin after a
   // minimize/restore or fullscreen toggle. m_nChildW < 0 means "not docked".
   int            m_nChildX;
   int            m_nChildY;
   int            m_nChildW;
   int            m_nChildH;

   virtual void ApplyChildGeometry ();

private:
   void CursorShow (SNEEZE::eCURSOR eCursor);

   SDL_Renderer*  m_pSDLRenderer;
   SDL_Texture*   m_pTexture;
   int            m_nWidth_Pending;
   int            m_nHeight_Pending;
   int            m_nWidth;
   int            m_nHeight;

   std::function<void(SDL_Renderer*)> m_fnOverlay;
   std::mutex     m_textureMutex;
   std::string    m_sName;

   // Rising-edge latches for the movement-speed keys ('+'/'-'/'/') and the zoom
   // keys (Ctrl with '+'/'-'/'*') so a held key advances one notch per press.
   bool           m_bPrevPlus;
   bool           m_bPrevMinus;
   bool           m_bPrevSlash;
   bool           m_bPrevStar;
   bool           m_bPrevLeft;

   // Ctrl+wheel travel not yet spent on a zoom notch (a fine-grained wheel
   // sends fractions of a notch).
   float          m_dScrollY_Zoom;

   // SDL's pointer position goes stale while another window (the ellipsis
   // menu's modal loop) has the mouse, so the press that ends it is followed
   // by one motion whose relative step spans the whole trip. The first
   // motion after a press only moves the pointer.
   bool           m_bMouseStale;

   // The keys are a text field's, or were and some are still down: the Enter or
   // Escape that ends the typing is not also a key for the scene.
   bool           m_bTyping;

   SDL_Cursor*    m_apCursor[SNEEZE::kCURSOR_REFUSE + 1];
   SDL_Cursor*    m_pCursor;           // the one shown last

#ifdef TEMPORARY_DIGIT_KEYS
   unsigned       m_nDigitsPrev;
   unsigned       m_aKeyPrev[32];
   int            m_nKeyPrev;
#endif
};

} // namespace RUBIDIUM

#endif // RUBIDIUM_CANVAS_CANVAS_H
