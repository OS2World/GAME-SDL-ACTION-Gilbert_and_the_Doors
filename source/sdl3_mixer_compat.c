/* sdl3_mixer_compat.c - the SDL2_mixer calls a game needs, on top of SDL3_mixer.
 * This helper may be used, changed and distributed freely (public domain).
 *
 * Not the same as SDL2_mixer: the finished callbacks run on the audio thread
 * (as before) and a paused channel still counts as busy. */
#include "sdl3_mixer_compat.h"

#define MAX_TRACKS 64

static MIX_Mixer *mixer;
static MIX_Track *tracks[MAX_TRACKS];
static int num_tracks, reserved;
static int channel_volume[MAX_TRACKS];
static int chunk_volume[MAX_TRACKS];    /* volume of the chunk on each channel */
static MIX_Track *music_track;
static int music_volume = MIX_MAX_VOLUME;
static void (*music_finished)(void);
static void (*channel_finished)(int);
static int music_halting;

static void apply_gain(int c)
{
    MIX_SetTrackGain(tracks[c], (channel_volume[c] / 128.0f) * (chunk_volume[c] / 128.0f));
}

static void SDLCALL music_stopped(void *userdata, MIX_Track *track)
{
    if (music_finished && !music_halting)
        music_finished();
}

static void SDLCALL channel_stopped(void *userdata, MIX_Track *track)
{
    if (channel_finished)
        channel_finished((int)(intptr_t)userdata);
}

int Mix_Init(int flags)
{
    return flags;
}

void Mix_Quit(void)
{
}

int Mix_OpenAudio(int frequency, int format, int channels, int chunksize)
{
    SDL_AudioSpec spec;

    if (mixer)
        return 0;
    if (!MIX_Init())
        return -1;
    spec.freq = frequency;
    spec.format = (SDL_AudioFormat)format;
    spec.channels = channels;
    mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec);
    if (!mixer) {
        MIX_Quit();
        return -1;
    }
    music_track = MIX_CreateTrack(mixer);
    MIX_SetTrackStoppedCallback(music_track, music_stopped, NULL);
    Mix_AllocateChannels(MIX_CHANNELS);
    return 0;
}

void Mix_CloseAudio(void)
{
    int i;

    if (!mixer)
        return;
    music_finished = NULL;
    channel_finished = NULL;
    MIX_DestroyMixer(mixer);    /* destroys the tracks too */
    mixer = NULL;
    music_track = NULL;
    for (i = 0; i < MAX_TRACKS; i++)
        tracks[i] = NULL;
    num_tracks = reserved = 0;
    MIX_Quit();
}

int Mix_QuerySpec(int *frequency, Uint16 *format, int *channels)
{
    SDL_AudioSpec spec;

    if (!mixer || !MIX_GetMixerFormat(mixer, &spec))
        return 0;
    if (frequency) *frequency = spec.freq;
    if (format) *format = (Uint16)spec.format;
    if (channels) *channels = spec.channels;
    return 1;
}

int Mix_AllocateChannels(int count)
{
    int i;

    if (count < 0 || !mixer)
        return num_tracks;
    if (count > MAX_TRACKS)
        count = MAX_TRACKS;
    for (i = num_tracks; i < count; i++) {
        tracks[i] = MIX_CreateTrack(mixer);
        channel_volume[i] = MIX_MAX_VOLUME;
        chunk_volume[i] = MIX_MAX_VOLUME;
        MIX_SetTrackStoppedCallback(tracks[i], channel_stopped, (void *)(intptr_t)i);
    }
    for (i = count; i < num_tracks; i++) {
        MIX_DestroyTrack(tracks[i]);
        tracks[i] = NULL;
    }
    num_tracks = count;
    return num_tracks;
}

int Mix_ReserveChannels(int count)
{
    reserved = count < num_tracks ? count : num_tracks;
    return reserved;
}

static Mix_Chunk *new_chunk(MIX_Audio *audio)
{
    Mix_Chunk *chunk;

    if (!audio)
        return NULL;
    chunk = (Mix_Chunk *)SDL_malloc(sizeof(*chunk));
    chunk->audio = audio;
    chunk->volume = MIX_MAX_VOLUME;
    return chunk;
}

static Mix_Music *new_music(MIX_Audio *audio)
{
    Mix_Music *music;

    if (!audio)
        return NULL;
    music = (Mix_Music *)SDL_malloc(sizeof(*music));
    music->audio = audio;
    return music;
}

Mix_Chunk *Mix_LoadWAV(const char *file)
{
    return mixer ? new_chunk(MIX_LoadAudio(mixer, file, true)) : NULL;
}

Mix_Chunk *Mix_LoadWAV_RW(SDL_IOStream *io, int freesrc)
{
    return mixer ? new_chunk(MIX_LoadAudio_IO(mixer, io, true, freesrc != 0)) : NULL;
}

Mix_Music *Mix_LoadMUS(const char *file)
{
    return mixer ? new_music(MIX_LoadAudio(mixer, file, false)) : NULL;
}

Mix_Music *Mix_LoadMUS_RW(SDL_IOStream *io, int freesrc)
{
    return mixer ? new_music(MIX_LoadAudio_IO(mixer, io, false, freesrc != 0)) : NULL;
}

void Mix_FreeChunk(Mix_Chunk *chunk)
{
    if (chunk) {
        if (mixer)
            MIX_DestroyAudio(chunk->audio);
        SDL_free(chunk);
    }
}

void Mix_FreeMusic(Mix_Music *music)
{
    if (music) {
        if (mixer)
            MIX_DestroyAudio(music->audio);
        SDL_free(music);
    }
}

static int start_track(MIX_Track *track, MIX_Audio *audio, int loops, int fade_ms)
{
    SDL_PropertiesID props = SDL_CreateProperties();
    bool ok;

    SDL_SetNumberProperty(props, MIX_PROP_PLAY_LOOPS_NUMBER, loops);
    if (fade_ms > 0)
        SDL_SetNumberProperty(props, MIX_PROP_PLAY_FADE_IN_MILLISECONDS_NUMBER, fade_ms);
    ok = MIX_SetTrackAudio(track, audio) && MIX_PlayTrack(track, props);
    SDL_DestroyProperties(props);
    return ok ? 0 : -1;
}

int Mix_FadeInChannel(int channel, Mix_Chunk *chunk, int loops, int ms)
{
    int i;

    if (!mixer || !chunk)
        return -1;
    if (channel < 0) {
        for (i = reserved; i < num_tracks; i++)
            if (!MIX_TrackPlaying(tracks[i]) && !MIX_TrackPaused(tracks[i]))
                break;
        channel = i;
    }
    if (channel >= num_tracks) {
        SDL_SetError("No free channels available");
        return -1;
    }
    chunk_volume[channel] = chunk->volume;
    apply_gain(channel);
    return start_track(tracks[channel], chunk->audio, loops, ms) ? -1 : channel;
}

int Mix_PlayChannel(int channel, Mix_Chunk *chunk, int loops)
{
    return Mix_FadeInChannel(channel, chunk, loops, 0);
}

int Mix_PlayChannelTimed(int channel, Mix_Chunk *chunk, int loops, int ticks)
{
    /* the time limit is not supported */
    return Mix_FadeInChannel(channel, chunk, loops, 0);
}

int Mix_FadeOutChannel(int channel, int ms)
{
    int i;

    for (i = 0; i < num_tracks; i++)
        if (channel < 0 || i == channel)
            MIX_StopTrack(tracks[i], ms > 0 ? MIX_TrackMSToFrames(tracks[i], ms) : 0);
    return 0;
}

int Mix_HaltChannel(int channel)
{
    return Mix_FadeOutChannel(channel, 0);
}

int Mix_Playing(int channel)
{
    int i, n = 0;

    for (i = 0; i < num_tracks; i++)
        if ((channel < 0 || i == channel)
            && (MIX_TrackPlaying(tracks[i]) || MIX_TrackPaused(tracks[i])))
            n++;
    return n;
}

void Mix_Pause(int channel)
{
    int i;

    for (i = 0; i < num_tracks; i++)
        if (channel < 0 || i == channel)
            MIX_PauseTrack(tracks[i]);
}

void Mix_Resume(int channel)
{
    int i;

    for (i = 0; i < num_tracks; i++)
        if (channel < 0 || i == channel)
            MIX_ResumeTrack(tracks[i]);
}

int Mix_Volume(int channel, int volume)
{
    int i, old = 0;

    for (i = 0; i < num_tracks; i++)
        if (channel < 0 || i == channel) {
            old = channel_volume[i];
            if (volume >= 0) {
                channel_volume[i] = volume > MIX_MAX_VOLUME ? MIX_MAX_VOLUME : volume;
                apply_gain(i);
            }
        }
    return old;
}

int Mix_VolumeChunk(Mix_Chunk *chunk, int volume)
{
    int old;

    if (!chunk)
        return -1;
    old = chunk->volume;
    if (volume >= 0)
        chunk->volume = volume > MIX_MAX_VOLUME ? MIX_MAX_VOLUME : volume;
    return old;
}

int Mix_SetPanning(int channel, Uint8 left, Uint8 right)
{
    MIX_StereoGains gains;

    if (channel < 0 || channel >= num_tracks)
        return 0;
    gains.left = left / 255.0f;
    gains.right = right / 255.0f;
    return MIX_SetTrackStereo(tracks[channel], (left == 255 && right == 255) ? NULL : &gains) ? 1 : 0;
}

void Mix_ChannelFinished(void (*callback)(int channel))
{
    channel_finished = callback;
}

int Mix_FadeInMusic(Mix_Music *music, int loops, int ms)
{
    int r;

    if (!mixer || !music)
        return -1;
    music_halting = 1;
    MIX_StopTrack(music_track, 0);
    music_halting = 0;
    MIX_SetTrackGain(music_track, music_volume / 128.0f);
    /* SDL2_mixer: loops 0 and 1 both play once, -1 loops for ever */
    r = start_track(music_track, music->audio, loops > 0 ? loops - 1 : loops, ms);
    return r;
}

int Mix_PlayMusic(Mix_Music *music, int loops)
{
    return Mix_FadeInMusic(music, loops, 0);
}

int Mix_FadeOutMusic(int ms)
{
    if (!mixer)
        return 0;
    return MIX_StopTrack(music_track, ms > 0 ? MIX_TrackMSToFrames(music_track, ms) : 0) ? 1 : 0;
}

int Mix_HaltMusic(void)
{
    if (mixer)
        MIX_StopTrack(music_track, 0);
    return 0;
}

void Mix_PauseMusic(void)
{
    if (mixer) MIX_PauseTrack(music_track);
}

void Mix_ResumeMusic(void)
{
    if (mixer) MIX_ResumeTrack(music_track);
}

void Mix_RewindMusic(void)
{
    if (mixer) MIX_SetTrackPlaybackPosition(music_track, 0);
}

int Mix_PausedMusic(void)
{
    return mixer && MIX_TrackPaused(music_track) ? 1 : 0;
}

int Mix_PlayingMusic(void)
{
    return mixer && (MIX_TrackPlaying(music_track) || MIX_TrackPaused(music_track)) ? 1 : 0;
}

int Mix_VolumeMusic(int volume)
{
    int old = music_volume;

    if (volume >= 0) {
        music_volume = volume > MIX_MAX_VOLUME ? MIX_MAX_VOLUME : volume;
        if (mixer)
            MIX_SetTrackGain(music_track, music_volume / 128.0f);
    }
    return old;
}

void Mix_HookMusicFinished(void (*callback)(void))
{
    music_finished = callback;
}
