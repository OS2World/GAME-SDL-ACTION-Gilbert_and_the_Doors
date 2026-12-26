/* sdl12_compat.h - the SDL 1.2 screen calls used by these games, on SDL3 (public domain).
 * The game draws into an ordinary surface; SDL_Flip/SDL_UpdateRect(s) show it in a window,
 * scaled with its aspect ratio kept. */
#ifndef SDL12_COMPAT_H
#define SDL12_COMPAT_H

#include <SDL3/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

/* SDL 1.2 video flags */
#ifndef SDL_SWSURFACE
#define SDL_SWSURFACE   0x00000000
#endif
#define SDL_HWSURFACE   0x00000000
#define SDL_ASYNCBLIT   0x00000000
#define SDL_ANYFORMAT   0x00000000
#define SDL_DOUBLEBUF   0x00000000
#define SDL_HWPALETTE   0x00000000
#define SDL_HWACCEL     0x00000000
#define SDL_NOFRAME     0x00000000
#define SDL_RLEACCEL12  0x00000000
#define SDL_RESIZABLE   0x00000010
#define SDL_FULLSCREEN  0x80000000u
#define SDL_SRCCOLORKEY 0x00001000
#define SDL_SRCALPHA    0x00010000
#ifndef SDL_RLEACCEL
#define SDL_RLEACCEL    0x00000000
#endif

SDL_Surface *SDL_SetVideoMode(int width, int height, int bpp, Uint32 flags);
SDL_Surface *SDL_GetVideoSurface(void);
int  SDL_Flip(SDL_Surface *screen);
void SDL_UpdateRect(SDL_Surface *screen, int x, int y, int w, int h);
void SDL_UpdateRects(SDL_Surface *screen, int numrects, SDL_Rect *rects);

void SDL_WM_SetCaption(const char *title, const char *icon);
void SDL_WM_SetIcon(SDL_Surface *icon, Uint8 *mask);
int  SDL_WM_ToggleFullScreen(SDL_Surface *surface);
int  SDL_WM_IconifyWindow(void);

int  SDL_SetColors(SDL_Surface *surface, SDL_Color *colors, int first, int count);
SDL_Surface *SDL_DisplayFormat(SDL_Surface *surface);
SDL_Surface *SDL_DisplayFormatAlpha(SDL_Surface *surface);
SDL_Surface *SDL12_CreateRGBSurface(Uint32 flags, int w, int h, int depth,
                                    Uint32 r, Uint32 g, Uint32 b, Uint32 a);
int  SDL12_SetAlpha(SDL_Surface *surface, Uint32 flags, Uint8 alpha);
int  SDL12_SetColorKey(SDL_Surface *surface, Uint32 flags, Uint32 key);

/* events: mouse positions are given in game coordinates, and the character a key
 * press produces is remembered for SDL12_Unicode() (SDL 1.2 keysym.unicode) */
int    SDL12_PollEvent(SDL_Event *event);
int    SDL12_WaitEvent(SDL_Event *event);
Uint16 SDL12_Unicode(const SDL_Event *event);
Uint32 SDL12_GetMouseState(int *x, int *y);
/* SDL 1.2 SDL_GetKeyState() was indexed by key code: ask about one key instead */
int    SDL12_KeyDown(SDL_Keycode key);

typedef SDL_Keymod  SDLMod;
typedef SDL_Keycode SDLKey;

#define SDL_SetAlpha          SDL12_SetAlpha
#define SDL_EnableUNICODE(on) 1
#define SDL_EnableKeyRepeat(delay, interval) 0
#define SDL_DEFAULT_REPEAT_DELAY    500
#define SDL_DEFAULT_REPEAT_INTERVAL 30

#define SDL_CreateRGBSurface SDL12_CreateRGBSurface
#define SDL_AllocSurface     SDL12_CreateRGBSurface

#ifndef SDL12_COMPAT_IMPLEMENTATION
#define SDL_PollEvent      SDL12_PollEvent
#define SDL_WaitEvent      SDL12_WaitEvent
#define SDL_GetMouseState  SDL12_GetMouseState
#endif

#ifdef __cplusplus
}
#endif

#endif
