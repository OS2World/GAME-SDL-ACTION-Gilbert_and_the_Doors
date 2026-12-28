/* sdl12_compat.c - see sdl12_compat.h (public domain). */
#define SDL12_COMPAT_IMPLEMENTATION
#include <SDL3/SDL.h>
#include "sdl12_compat.h"

static SDL_Window  *window;
static SDL_Surface *screen;
static char         caption[256] = "SDL";
static Uint16       last_unicode;

/* where the game picture sits inside the window surface */
static SDL_Rect view;

static void find_view(int win_w, int win_h)
{
    float sx, sy, s;

    if (!screen)
        return;
    sx = (float)win_w / screen->w;
    sy = (float)win_h / screen->h;
    s = sx < sy ? sx : sy;
    view.w = (int)(screen->w * s);
    view.h = (int)(screen->h * s);
    view.x = (win_w - view.w) / 2;
    view.y = (win_h - view.h) / 2;
}

/* Alt+Enter toggles full screen in every game; the game never sees the key.
 * The event watch notices it even in loops that only read the key state, and the
 * switch happens at the next frame or event call. */
#include <unistd.h>

/* Ctrl+X quits every game.  The game is asked to close first, so it can save;
 * if it is still running after three seconds the process is ended. */
static Uint32 SDLCALL quit_key_force(void *unused, SDL_TimerID id, Uint32 interval)
{
    (void)unused; (void)id; (void)interval;
    _exit(0);
    return 0;
}

static bool SDLCALL quit_key_watch(void *unused, SDL_Event *e)
{
    (void)unused;
    if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat && e->key.key == SDLK_X &&
        (e->key.mod & SDL_KMOD_CTRL) && !(e->key.mod & SDL_KMOD_ALT)) {
        SDL_Event quit;
        SDL_zero(quit);
        quit.type = SDL_EVENT_QUIT;
        SDL_PushEvent(&quit);
        SDL_AddTimer(3000, quit_key_force, NULL);
    }
    return true;
}

static int alt_enter_pending;

static int alt_enter(const SDL_Event *e)
{
    return e->type == SDL_EVENT_KEY_DOWN && (e->key.mod & SDL_KMOD_ALT) &&
           (e->key.key == SDLK_RETURN || e->key.key == SDLK_KP_ENTER);
}

static bool SDLCALL alt_enter_watch(void *unused, SDL_Event *e)
{
    (void)unused;
    if (alt_enter(e) && !e->key.repeat)
        alt_enter_pending = 1;
    return true;
}

static void alt_enter_apply(void)
{
    if (alt_enter_pending) {
        alt_enter_pending = 0;
        SDL_WM_ToggleFullScreen(NULL);
    }
}

static void present(void)
{
    alt_enter_apply();
    SDL_Surface *ws;

    if (!window || !screen)
        return;
    ws = SDL_GetWindowSurface(window);
    if (!ws)
        return;
    find_view(ws->w, ws->h);
    if (view.x || view.y)
        SDL_FillSurfaceRect(ws, NULL, 0);
    if (SDL_ISPIXELFORMAT_INDEXED(screen->format)) {
        /* a palette picture cannot be stretched directly: convert it first */
        SDL_Surface *rgb = SDL_ConvertSurface(screen, SDL_PIXELFORMAT_XRGB8888);
        if (rgb) {
            SDL_BlitSurfaceScaled(rgb, NULL, ws, &view, SDL_SCALEMODE_NEAREST);
            SDL_DestroySurface(rgb);
        }
    } else {
        SDL_BlitSurfaceScaled(screen, NULL, ws, &view, SDL_SCALEMODE_NEAREST);
    }
    SDL_UpdateWindowSurface(window);
}

SDL_Surface *SDL_SetVideoMode(int width, int height, int bpp, Uint32 flags)
{
    SDL_PropertiesID props;
    int scale = 1;
    bool full = (flags & SDL_FULLSCREEN) != 0;

    if (!SDL_WasInit(SDL_INIT_VIDEO) && !SDL_InitSubSystem(SDL_INIT_VIDEO))
        return NULL;
    /* small games get a window twice their size */
    if (width <= 400 && height <= 300)
        scale = 2;

    if (screen) {
        SDL_DestroySurface(screen);
        screen = NULL;
    }
    /* the depth the game asked for; present() converts to the window's format */
    screen = SDL12_CreateRGBSurface(0, width, height, bpp == 8 || bpp == 16 ? bpp : 32, 0, 0, 0, 0);
    if (!screen)
        return NULL;

    if (!window) {
        props = SDL_CreateProperties();
        SDL_SetStringProperty(props, SDL_PROP_WINDOW_CREATE_TITLE_STRING, caption);
        SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_X_NUMBER, SDL_WINDOWPOS_CENTERED);
        SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_Y_NUMBER, SDL_WINDOWPOS_CENTERED);
        SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, width * scale);
        SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, height * scale);
        SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_FULLSCREEN_BOOLEAN, full);
        SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_RESIZABLE_BOOLEAN,
                               (flags & SDL_RESIZABLE) != 0);
        window = SDL_CreateWindowWithProperties(props);
        SDL_DestroyProperties(props);
        if (!window)
            return NULL;
        SDL_StartTextInput(window);
        SDL_AddEventWatch(quit_key_watch, NULL);
        SDL_AddEventWatch(alt_enter_watch, NULL);
    } else {
        SDL_SetWindowFullscreen(window, full);
        if (!full)
            SDL_SetWindowSize(window, width * scale, height * scale);
        SDL_SyncWindow(window);
    }
    find_view(width * scale, height * scale);
    return screen;
}

SDL_Surface *SDL_GetVideoSurface(void) { return screen; }

int SDL_Flip(SDL_Surface *s) { (void)s; present(); return 0; }

void SDL_UpdateRect(SDL_Surface *s, int x, int y, int w, int h)
{
    (void)x; (void)y; (void)w; (void)h;
    if (s == screen)
        present();
}

void SDL_UpdateRects(SDL_Surface *s, int n, SDL_Rect *r)
{
    (void)n; (void)r;
    if (s == screen)
        present();
}

void SDL_WM_SetCaption(const char *title, const char *icon)
{
    (void)icon;
    if (title)
        SDL_strlcpy(caption, title, sizeof(caption));
    if (window)
        SDL_SetWindowTitle(window, caption);
}

void SDL_WM_SetIcon(SDL_Surface *icon, Uint8 *mask)
{
    (void)mask;
    if (window && icon)
        SDL_SetWindowIcon(window, icon);
}

int SDL_WM_ToggleFullScreen(SDL_Surface *s)
{
    (void)s;
    if (!window)
        return 0;
    SDL_SetWindowFullscreen(window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
    SDL_SyncWindow(window);
    present();
    return 1;
}

int SDL_WM_IconifyWindow(void) { return window && SDL_MinimizeWindow(window); }

int SDL_SetColors(SDL_Surface *s, SDL_Color *colors, int first, int count)
{
    SDL_Color c[256];
    SDL_Palette *p = s ? SDL_GetSurfacePalette(s) : NULL;
    int i;

    if (!p || first < 0 || count < 0 || first + count > 256)
        return 0;
    for (i = 0; i < count; i++) {
        c[i] = colors[i];
        c[i].a = 255;   /* 1.2 colours had no alpha */
    }
    return SDL_SetPaletteColors(p, c, first, count);
}

SDL_Surface *SDL_DisplayFormat(SDL_Surface *s)
{
    /* SDL 1.2 gives the screen's format: games read the pixels in that size */
    SDL_Surface *v = SDL_GetVideoSurface();

    if (v && !SDL_ISPIXELFORMAT_INDEXED(v->format))
        return SDL_ConvertSurface(s, v->format);
    return SDL_ConvertSurface(s, SDL_PIXELFORMAT_XRGB8888);
}

SDL_Surface *SDL_DisplayFormatAlpha(SDL_Surface *s)
{
    return SDL_ConvertSurface(s, SDL_PIXELFORMAT_ARGB8888);
}

SDL_Surface *SDL12_CreateRGBSurface(Uint32 flags, int w, int h, int depth,
                                    Uint32 r, Uint32 g, Uint32 b, Uint32 a)
{
    SDL_PixelFormat format;
    SDL_Surface *s;

    (void)flags;
    if (!r && !g && !b && !a && depth == 8) {
        s = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_INDEX8);
        if (s)
            SDL_CreateSurfacePalette(s);
        return s;
    }
    if (!r && !g && !b && !a)
        format = depth == 16 ? SDL_PIXELFORMAT_RGB565 : SDL_PIXELFORMAT_XRGB8888;
    else {
        format = SDL_GetPixelFormatForMasks(depth, r, g, b, a);
        /* SDL 1.2 allowed e.g. 32 bits declared with 5-6-5 masks */
        if (format == SDL_PIXELFORMAT_UNKNOWN && !((r | g | b | a) >> 16))
            format = SDL_GetPixelFormatForMasks(16, r, g, b, a);
    }
    return SDL_CreateSurface(w, h, format);
}

int SDL12_SetAlpha(SDL_Surface *s, Uint32 flags, Uint8 alpha)
{
    if (!s)
        return -1;
    if (flags & SDL_SRCALPHA) {
        SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_BLEND);
        /* SDL 1.2 ignored the surface alpha when there is an alpha channel */
        SDL_SetSurfaceAlphaMod(s, SDL_ISPIXELFORMAT_ALPHA(s->format) ? 255 : alpha);
    } else {
        SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_NONE);
        SDL_SetSurfaceAlphaMod(s, 255);
    }
    return 0;
}

int SDL12_SetColorKey(SDL_Surface *s, Uint32 flags, Uint32 key)
{
    return SDL_SetSurfaceColorKey(s, (flags & SDL_SRCCOLORKEY) != 0, key) ? 0 : -1;
}

static void to_game(float *x, float *y)
{
    if (!screen || view.w <= 0 || view.h <= 0)
        return;
    *x = (*x - view.x) * screen->w / view.w;
    *y = (*y - view.y) * screen->h / view.h;
    if (*x < 0) *x = 0;
    if (*y < 0) *y = 0;
    if (*x > screen->w - 1) *x = (float)(screen->w - 1);
    if (*y > screen->h - 1) *y = (float)(screen->h - 1);
}

static void translate(SDL_Event *e)
{
    switch (e->type) {
    case SDL_EVENT_MOUSE_MOTION:
        to_game(&e->motion.x, &e->motion.y);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        to_game(&e->button.x, &e->button.y);
        break;
    case SDL_EVENT_KEY_DOWN: {
        SDL_Keycode k = SDL_GetKeyFromScancode(e->key.scancode, e->key.mod, false);
        /* control keys kept their ASCII value in SDL 1.2 */
        last_unicode = (k < 0x10000 && k != SDLK_DELETE) ? (Uint16)k : 0;
        break;
    }
    case SDL_EVENT_WINDOW_EXPOSED:
        present();
        break;
    default:
        break;
    }
}

int SDL12_PollEvent(SDL_Event *e)
{
    SDL_Event local;

    if (!e)
        e = &local;
    for (;;) {
        if (!SDL_PollEvent(e))
            return 0;
        if (alt_enter(e)) {
            alt_enter_apply();
            continue;
        }
        if (e->type == SDL_EVENT_TEXT_INPUT)   /* 1.2 had no such event */
            continue;
        translate(e);
        return 1;
    }
}

int SDL12_WaitEvent(SDL_Event *e)
{
    SDL_Event local;

    if (!e)
        e = &local;
    for (;;) {
        if (!SDL_WaitEvent(e))
            return 0;
        if (alt_enter(e)) {
            alt_enter_apply();
            continue;
        }
        if (e->type == SDL_EVENT_TEXT_INPUT)
            continue;
        translate(e);
        return 1;
    }
}

Uint16 SDL12_Unicode(const SDL_Event *e)
{
    (void)e;
    return last_unicode;
}

Uint32 SDL12_GetMouseState(int *x, int *y)
{
    float fx, fy;
    Uint32 buttons = SDL_GetMouseState(&fx, &fy);

    to_game(&fx, &fy);
    if (x) *x = (int)fx;
    if (y) *y = (int)fy;
    return buttons;
}

int SDL12_KeyDown(SDL_Keycode key)
{
    const bool *state = SDL_GetKeyboardState(NULL);
    SDL_Scancode sc = SDL_GetScancodeFromKey(key, NULL);

    return sc != SDL_SCANCODE_UNKNOWN && state[sc];
}
