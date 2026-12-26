/* sdl3_mixer_compat.h - the SDL2_mixer calls a game needs, on top of SDL3_mixer.
 * This helper may be used, changed and distributed freely (public domain). */
#ifndef SDL3_MIXER_COMPAT_H
#define SDL3_MIXER_COMPAT_H

#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Mix_Chunk { MIX_Audio *audio; int volume; } Mix_Chunk;
typedef struct Mix_Music { MIX_Audio *audio; } Mix_Music;

#define MIX_MAX_VOLUME          128
#define MIX_CHANNELS            8
#define MIX_DEFAULT_FREQUENCY   44100
#define MIX_DEFAULT_FORMAT      SDL_AUDIO_S16
#define MIX_DEFAULT_CHANNELS    2
#define MIX_INIT_FLAC 0x01
#define MIX_INIT_MOD  0x02
#define MIX_INIT_MP3  0x08
#define MIX_INIT_OGG  0x10
#define MIX_INIT_MID  0x20
#define MIX_INIT_OPUS 0x40
typedef enum { MIX_NO_FADING, MIX_FADING_OUT, MIX_FADING_IN } Mix_Fading;

#define Mix_GetError SDL_GetError
#define Mix_SetError SDL_SetError

int  Mix_Init(int flags);
void Mix_Quit(void);
int  Mix_OpenAudio(int frequency, int format, int channels, int chunksize);
void Mix_CloseAudio(void);
int  Mix_QuerySpec(int *frequency, Uint16 *format, int *channels);
int  Mix_AllocateChannels(int count);
int  Mix_ReserveChannels(int count);

Mix_Chunk *Mix_LoadWAV(const char *file);
Mix_Chunk *Mix_LoadWAV_RW(SDL_IOStream *io, int freesrc);
Mix_Music *Mix_LoadMUS(const char *file);
Mix_Music *Mix_LoadMUS_RW(SDL_IOStream *io, int freesrc);
void Mix_FreeChunk(Mix_Chunk *chunk);
void Mix_FreeMusic(Mix_Music *music);

int  Mix_PlayChannel(int channel, Mix_Chunk *chunk, int loops);
int  Mix_FadeInChannel(int channel, Mix_Chunk *chunk, int loops, int ms);
int  Mix_PlayChannelTimed(int channel, Mix_Chunk *chunk, int loops, int ticks);
int  Mix_HaltChannel(int channel);
int  Mix_FadeOutChannel(int channel, int ms);
int  Mix_Playing(int channel);
void Mix_Pause(int channel);
void Mix_Resume(int channel);
int  Mix_Volume(int channel, int volume);
int  Mix_VolumeChunk(Mix_Chunk *chunk, int volume);
int  Mix_SetPanning(int channel, Uint8 left, Uint8 right);
void Mix_ChannelFinished(void (*callback)(int channel));

int  Mix_PlayMusic(Mix_Music *music, int loops);
int  Mix_FadeInMusic(Mix_Music *music, int loops, int ms);
int  Mix_FadeOutMusic(int ms);
int  Mix_HaltMusic(void);
void Mix_PauseMusic(void);
void Mix_ResumeMusic(void);
void Mix_RewindMusic(void);
int  Mix_PausedMusic(void);
int  Mix_PlayingMusic(void);
int  Mix_VolumeMusic(int volume);
void Mix_HookMusicFinished(void (*callback)(void));

#ifdef __cplusplus
}
#endif
#endif
