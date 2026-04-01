/*
 * SDL3AudioRenderer -- AudioRendererInterface implementation using SDL3 audio.
 *
 * SFX: 32 software-mixed channels → single output stream (no per-channel
 * streams, no additive clipping, no stream churn).
 * Music: 1 streaming channel (own bound stream).
 * VQA: 1 movie audio channel (own bound stream).
 *
 * Output format: signed 16-bit stereo, 22050 Hz.
 */

#include <SDL3/SDL.h>
#include "audio_renderer.h"
#include "aud_decode.h"
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <ctime>
#include "dbg.h"

/* ------------------------------------------------------------------ */
/*  Audio diagnostic log — one file per session, timestamped lines     */
/* ------------------------------------------------------------------ */
static FILE* g_audio_log = nullptr;
static bool g_audio_shutdown_done = false;

static void audio_log_open(void)
{
    if (g_audio_log) return;

    /* Build filename with session timestamp */
    time_t now = time(nullptr);
    struct tm* t = localtime(&now);
    char fname[128];
    snprintf(fname, sizeof(fname), "audio_log_%04d%02d%02d_%02d%02d%02d.txt",
             t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
             t->tm_hour, t->tm_min, t->tm_sec);

    g_audio_log = fopen(fname, "w");
    if (g_audio_log) {
        fprintf(g_audio_log, "=== Audio session started %04d-%02d-%02d %02d:%02d:%02d ===\n",
                t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
                t->tm_hour, t->tm_min, t->tm_sec);
        fflush(g_audio_log);
    }
}

static void audio_log_close(void)
{
    if (g_audio_log) {
        fprintf(g_audio_log, "=== Audio session ended ===\n");
        fclose(g_audio_log);
        g_audio_log = nullptr;
    }
}

void Audio_Log(const char* fmt, ...)
{
    unsigned ticks = (unsigned)SDL_GetTicks();
    va_list ap;

    /* Console output — compiled out when DEBUG_AUDIO not defined */
#if defined(DEBUG_AUDIO)
    {
        char buf[512];
        va_start(ap, fmt);
        vsnprintf(buf, sizeof(buf), fmt, ap);
        va_end(ap);
        DBG_AUD("%s", buf);
    }
#endif

    /* Persistent log file */
    if (g_audio_log) {
        va_start(ap, fmt);
        fprintf(g_audio_log, "[%8u] ", ticks);
        vfprintf(g_audio_log, fmt, ap);
        fprintf(g_audio_log, "\n");
        fflush(g_audio_log);
        va_end(ap);
    }
}

/* ------------------------------------------------------------------ */
/*  External file I/O wrappers (defined in the engine bridge layer)   */
/* ------------------------------------------------------------------ */
class CCFileClass;
class MixFileClass;
extern int   ccfile_read(CCFileClass* f, void* buf, int nbytes);
extern int   ccfile_seek(CCFileClass* f, long offset, int whence);
extern void* vqa_open_file(const char* filename);
extern void  vqa_close_file(void* file);

/* MixFileClass::Retrieve — returns pointer to file data inside a MIX archive */
extern void const* MixFile_Retrieve(const char* filename);

/* ------------------------------------------------------------------ */
/*  Constants                                                          */
/* ------------------------------------------------------------------ */
/* Original Westwood engine used MAX_SFX=5 with DirectSound hardware mixing
 * (no software mixing at all).  We software-mix into a single stream, so
 * keep the channel count low to match the original's design headroom. */
static const int NUM_CHANNELS        = 5;
static const int OUTPUT_RATE         = 22050;
static const int OUTPUT_CHANNELS     = 2;  /* stereo output */
static const int MUSIC_DECODE_CHUNK  = 2048; /* compressed bytes per refill */
static const int STREAM_LOW_WATER    = 16384; /* refill when queued < this (~370ms) */
static const int SFX_MIX_FRAMES     = 512;  /* frames per mix iteration (~23ms) */
static const int SFX_TARGET_QUEUED   = 2205; /* ~100ms buffer at 22050 Hz */
static const int SFX_HEADROOM_SHIFT  = 0;    /* no shift — original used DirectSound HW mixing with no attenuation */
static const int EVICT_FADE_FRAMES   = 64;   /* fade-out frames on channel eviction */

/* ------------------------------------------------------------------ */
/*  SfxChannel — stores pre-mixed PCM data in memory                   */
/* ------------------------------------------------------------------ */
struct SfxChannel {
    int16_t*    pcm;           /* stereo interleaved, at OUTPUT_RATE */
    int         length;        /* total frames (L+R pairs) */
    int         pos;           /* current playback position (frame index) */
    const void* sample_ptr;    /* for tracking by pointer */
    int         handle;
    int         priority;
    bool        active;
    int         drain_frames;  /* frames left to drain from SDL stream after mixing done */

    void reset() {
        if (pcm) { free(pcm); pcm = nullptr; }
        length       = 0;
        pos          = 0;
        sample_ptr   = nullptr;
        handle       = 0;
        priority     = 0;
        active       = false;
        drain_frames = 0;
    }
};

/* ------------------------------------------------------------------ */
/*  MusicChannel — uses a bound SDL_AudioStream for streaming          */
/* ------------------------------------------------------------------ */
struct MusicChannel {
    SDL_AudioStream* stream;
    int              handle;
    int              volume;       /* 0-255 */
    int              fade_ticks;
    int              fade_total;
    int              fade_start_vol;
    bool             active;

    void reset() {
        if (stream) { SDL_DestroyAudioStream(stream); stream = nullptr; }
        handle     = 0;
        volume     = 0;
        fade_ticks = 0;
        fade_total = 0;
        fade_start_vol = 0;
        active     = false;
    }
};

/* ------------------------------------------------------------------ */
/*  SDL3AudioRenderer                                                  */
/* ------------------------------------------------------------------ */
class SDL3AudioRenderer : public AudioRendererInterface {
public:
    SDL3AudioRenderer();
    ~SDL3AudioRenderer() override;

    bool open_device();
    void close_device();

    /* AudioRendererInterface */
    int  play_sample(const int16_t* pcm16, int num_samples,
                     int rate, int channels,
                     int priority, int volume, int pan,
                     const void* source_ptr = nullptr) override;
    int  stream_file(const char* filename, int volume) override;
    void stop(int handle) override;
    void stop_by_pointer(const void* sample_ptr) override;
    bool is_pointer_playing(const void* sample_ptr) override;
    int  status(int handle) override;
    void fade(int handle, int ticks) override;
    void set_score_volume(int volume) override;
    void callback() override;
    void queue_vqa_audio(const int16_t* pcm16, int num_samples,
                         int rate, int channels) override;
    void pause_vqa_audio() override;
    void resume_vqa_audio() override;

private:
    int  alloc_handle();
    int  find_channel(int handle);
    int  find_lowest_priority();
    void apply_volume_pan(const int16_t* src, int16_t* dst,
                          int num_samples, int src_channels,
                          int volume, int pan);
    int  read_music_bytes(void* buf, int nbytes);
    void refill_music();
    void mix_sfx();   /* software-mix SFX channels into sfx_stream_ */
    void destroy_stream(SDL_AudioStream*& s);  /* only safe at close_device() time */
    void stop_music_keep_stream();             /* clear music stream content, keep it bound */
    void stop_vqa_keep_stream();               /* clear VQA stream content, keep it bound */

    SDL_AudioDeviceID  device_;
    SDL_AudioStream*   sfx_stream_;      /* single output stream for all SFX */
    SfxChannel         channels_[NUM_CHANNELS];
    MusicChannel       music_;
    MusicChannel       vqa_;
    int                next_handle_;
    int                score_volume_;     /* 0-255 */

    /* Music streaming state */
    CCFileClass*       music_file_;
    const uint8_t*     music_mem_;
    int                music_mem_offset_;
    AUDHeaderType      music_header_;
    ADPCMState         music_adpcm_;
    int                music_bytes_left_;
    bool               music_streaming_;
    int                music_stream_rate_;  /* src rate of current music_.stream; 0 = none */
};

/* ------------------------------------------------------------------ */
/*  Implementation                                                     */
/* ------------------------------------------------------------------ */

SDL3AudioRenderer::SDL3AudioRenderer()
    : device_(0)
    , sfx_stream_(nullptr)
    , next_handle_(1)
    , score_volume_(255)
    , music_file_(nullptr)
    , music_mem_(nullptr)
    , music_mem_offset_(0)
    , music_bytes_left_(0)
    , music_streaming_(false)
    , music_stream_rate_(0)
{
    memset(channels_, 0, sizeof(channels_));
    memset(&music_, 0, sizeof(music_));
    memset(&vqa_, 0, sizeof(vqa_));
    memset(&music_header_, 0, sizeof(music_header_));
    memset(&music_adpcm_, 0, sizeof(music_adpcm_));
}

SDL3AudioRenderer::~SDL3AudioRenderer()
{
    if (!g_audio_shutdown_done) {
        close_device();
    }
}

bool SDL3AudioRenderer::open_device()
{
    if (device_) return true;

    SDL_AudioSpec spec;
    spec.format   = SDL_AUDIO_S16LE;
    spec.channels = OUTPUT_CHANNELS;
    spec.freq     = OUTPUT_RATE;

    device_ = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec);
    if (!device_) {
        Audio_Log("DEVICE FAILED: %s", SDL_GetError());
        return false;
    }

    /* Create the single SFX output stream */
    SDL_AudioSpec sfx_spec;
    sfx_spec.format   = SDL_AUDIO_S16LE;
    sfx_spec.channels = OUTPUT_CHANNELS;
    sfx_spec.freq     = OUTPUT_RATE;

    sfx_stream_ = SDL_CreateAudioStream(&sfx_spec, &sfx_spec);
    if (!sfx_stream_) {
        Audio_Log("SFX stream create failed: %s", SDL_GetError());
        SDL_CloseAudioDevice(device_);
        device_ = 0;
        return false;
    }

    if (!SDL_BindAudioStream(device_, sfx_stream_)) {
        Audio_Log("SFX stream bind failed: %s", SDL_GetError());
        SDL_DestroyAudioStream(sfx_stream_);
        sfx_stream_ = nullptr;
        SDL_CloseAudioDevice(device_);
        device_ = 0;
        return false;
    }

    Audio_Log("Device opened (id=%u, %d Hz, %d ch)",
              (unsigned)device_, spec.freq, spec.channels);
    return true;
}

void SDL3AudioRenderer::close_device()
{
    /* Close device FIRST to stop PipeWire/audio callbacks before freeing streams */
    if (device_) {
        SDL_CloseAudioDevice(device_);
        device_ = 0;
    }

    /* Stop music streaming */
    if (music_streaming_) {
        music_streaming_ = false;
        if (music_file_) {
            vqa_close_file(music_file_);
            music_file_ = nullptr;
        }
        music_mem_ = nullptr;
    }
    destroy_stream(music_.stream); music_.reset();
    destroy_stream(vqa_.stream);   vqa_.reset();

    for (int i = 0; i < NUM_CHANNELS; i++) {
        channels_[i].reset();
    }

    if (sfx_stream_) {
        SDL_DestroyAudioStream(sfx_stream_);
        sfx_stream_ = nullptr;
    }
}

int SDL3AudioRenderer::alloc_handle()
{
    int h = next_handle_++;
    if (next_handle_ <= 0) next_handle_ = 1;
    return h;
}

int SDL3AudioRenderer::find_channel(int handle)
{
    if (handle <= 0) return -1;
    if (music_.handle == handle) return -2;
    if (vqa_.handle == handle)   return -3;
    for (int i = 0; i < NUM_CHANNELS; i++) {
        if (channels_[i].active && channels_[i].handle == handle)
            return i;
    }
    return -1;
}

int SDL3AudioRenderer::find_lowest_priority()
{
    int lowest = 0;
    for (int i = 1; i < NUM_CHANNELS; i++) {
        if (channels_[i].priority < channels_[lowest].priority)
            lowest = i;
    }
    return lowest;
}

/*
 * Safely destroy a bound SDL_AudioStream: lock the device so PipeWire's
 * callback thread is not mid-access, unbind, unlock, then destroy.
 */
void SDL3AudioRenderer::destroy_stream(SDL_AudioStream*& s)
{
    if (!s) return;
    SDL_UnbindAudioStream(s);
    SDL_DestroyAudioStream(s);
    s = nullptr;
}

/*
 * Stop music: clear stream data so PipeWire gets silence, but keep the stream
 * permanently bound to avoid use-after-free in PipeWire's callback thread.
 */
void SDL3AudioRenderer::stop_music_keep_stream()
{
    if (music_streaming_) {
        music_streaming_ = false;
        if (music_file_) { vqa_close_file(music_file_); music_file_ = nullptr; }
        music_mem_ = nullptr;
    }
    if (music_.stream) SDL_ClearAudioStream(music_.stream);
    music_.handle        = 0;
    music_.volume        = 0;
    music_.fade_ticks    = 0;
    music_.fade_total    = 0;
    music_.fade_start_vol = 0;
    music_.active        = false;
}

/*
 * Stop VQA audio: clear stream data for silence, keep it bound to the device.
 * Never destroy a bound stream while PipeWire's process callback may be running.
 */
void SDL3AudioRenderer::stop_vqa_keep_stream()
{
    if (vqa_.stream) SDL_ClearAudioStream(vqa_.stream);
    vqa_.handle        = 0;
    vqa_.volume        = 0;
    vqa_.fade_ticks    = 0;
    vqa_.fade_total    = 0;
    vqa_.fade_start_vol = 0;
    vqa_.active        = false;
}

/*
 * Apply volume and pan, converting to stereo at OUTPUT_RATE.
 * Output is always stereo interleaved L/R.
 * num_samples is per-channel count.
 */
void SDL3AudioRenderer::apply_volume_pan(const int16_t* src, int16_t* dst,
                                          int num_samples, int src_channels,
                                          int volume, int pan)
{
    float vol = volume / 255.0f;
    /* Balance-style panning: center (pan=0) plays at full volume on both
     * channels; only the far side is attenuated as pan moves away. */
    float left_scale, right_scale;
    if (pan <= 0) {
        left_scale  = vol;
        right_scale = vol * (32767 + pan) / 32767.0f;
    } else {
        left_scale  = vol * (32767 - pan) / 32767.0f;
        right_scale = vol;
    }

    for (int i = 0; i < num_samples; i++) {
        int16_t left_in, right_in;
        if (src_channels == 2) {
            left_in  = src[i * 2];
            right_in = src[i * 2 + 1];
        } else {
            left_in  = src[i];
            right_in = src[i];
        }

        int left_out  = (int)(left_in * left_scale);
        int right_out = (int)(right_in * right_scale);

        /* Clamp */
        if (left_out > 32767) left_out = 32767;
        if (left_out < -32768) left_out = -32768;
        if (right_out > 32767) right_out = 32767;
        if (right_out < -32768) right_out = -32768;

        dst[i * 2]     = (int16_t)left_out;
        dst[i * 2 + 1] = (int16_t)right_out;
    }
}

int SDL3AudioRenderer::play_sample(const int16_t* pcm16, int num_samples,
                                    int rate, int channels,
                                    int priority, int volume, int pan,
                                    const void* source_ptr)
{
    if (!device_ || !sfx_stream_ || !pcm16 || num_samples <= 0) return 0;

    /* Retire finished channels, then find a free slot */
    for (int i = 0; i < NUM_CHANNELS; i++) {
        if (channels_[i].active && channels_[i].pos >= channels_[i].length) {
            channels_[i].reset();
        }
    }

    int slot = -1;
    for (int i = 0; i < NUM_CHANNELS; i++) {
        if (!channels_[i].active) {
            slot = i;
            break;
        }
    }

    if (slot < 0) {
        slot = find_lowest_priority();
        if (channels_[slot].priority > priority) {
            Audio_Log("SFX DROPPED (pri=%d) -- all %d channels busy, lowest_pri=%d",
                    priority, NUM_CHANNELS, channels_[slot].priority);
            return 0;
        }
        Audio_Log("Evicting ch%d (pri=%d) for new sound (pri=%d)",
                slot, channels_[slot].priority, priority);
        /* Fade out remaining samples to avoid a click at the cut point */
        if (channels_[slot].pcm && channels_[slot].pos < channels_[slot].length) {
            int remaining = channels_[slot].length - channels_[slot].pos;
            int fade_len = (remaining < EVICT_FADE_FRAMES) ? remaining : EVICT_FADE_FRAMES;
            int16_t* p = channels_[slot].pcm + channels_[slot].pos * OUTPUT_CHANNELS;
            for (int f = 0; f < fade_len; f++) {
                int scale = (fade_len - 1 - f);
                p[f * 2]     = (int16_t)((p[f * 2]     * scale) / fade_len);
                p[f * 2 + 1] = (int16_t)((p[f * 2 + 1] * scale) / fade_len);
            }
            /* Silence everything after the fade */
            if (remaining > fade_len) {
                memset(p + fade_len * OUTPUT_CHANNELS, 0,
                       (remaining - fade_len) * OUTPUT_CHANNELS * sizeof(int16_t));
            }
        }
        channels_[slot].reset();
    }

    /* Apply volume and pan → stereo buffer at source rate */
    int stereo_size = num_samples * OUTPUT_CHANNELS * (int)sizeof(int16_t);
    int16_t* stereo = (int16_t*)malloc(stereo_size);
    if (!stereo) return 0;

    apply_volume_pan(pcm16, stereo, num_samples, channels, volume, pan);

    /* Resample to OUTPUT_RATE if needed */
    int16_t* final_pcm = nullptr;
    int      final_frames = 0;

    if (rate != OUTPUT_RATE) {
        /* Use a transient SDL_AudioStream for offline resampling */
        SDL_AudioSpec src_spec;
        src_spec.format   = SDL_AUDIO_S16LE;
        src_spec.channels = OUTPUT_CHANNELS;
        src_spec.freq     = rate;

        SDL_AudioSpec dst_spec;
        dst_spec.format   = SDL_AUDIO_S16LE;
        dst_spec.channels = OUTPUT_CHANNELS;
        dst_spec.freq     = OUTPUT_RATE;

        SDL_AudioStream* rs = SDL_CreateAudioStream(&src_spec, &dst_spec);
        if (!rs) {
            free(stereo);
            return 0;
        }

        SDL_PutAudioStreamData(rs, stereo, stereo_size);
        SDL_FlushAudioStream(rs);
        free(stereo);

        int avail = SDL_GetAudioStreamAvailable(rs);
        if (avail <= 0) {
            SDL_DestroyAudioStream(rs);
            return 0;
        }

        final_pcm = (int16_t*)malloc(avail);
        if (!final_pcm) {
            SDL_DestroyAudioStream(rs);
            return 0;
        }
        int got = SDL_GetAudioStreamData(rs, final_pcm, avail);
        SDL_DestroyAudioStream(rs);

        if (got <= 0) {
            free(final_pcm);
            return 0;
        }
        final_frames = got / (OUTPUT_CHANNELS * (int)sizeof(int16_t));
    } else {
        /* Already at output rate */
        final_pcm = stereo;
        final_frames = num_samples;
    }

    /* Fade out the last EVICT_FADE_FRAMES frames to zero so the sample
     * doesn't end with a DC offset → click when the channel completes. */
    if (final_frames > EVICT_FADE_FRAMES) {
        int fade_start = final_frames - EVICT_FADE_FRAMES;
        int16_t* p = final_pcm + fade_start * OUTPUT_CHANNELS;
        for (int f = 0; f < EVICT_FADE_FRAMES; f++) {
            int scale = EVICT_FADE_FRAMES - 1 - f;
            p[f * 2]     = (int16_t)((p[f * 2]     * scale) / EVICT_FADE_FRAMES);
            p[f * 2 + 1] = (int16_t)((p[f * 2 + 1] * scale) / EVICT_FADE_FRAMES);
        }
    }

    int handle = alloc_handle();

    channels_[slot].pcm        = final_pcm;
    channels_[slot].length     = final_frames;
    channels_[slot].pos        = 0;
    channels_[slot].sample_ptr = source_ptr ? source_ptr : (const void*)pcm16;
    channels_[slot].handle     = handle;
    channels_[slot].priority   = priority;
    channels_[slot].active     = true;

    return handle;
}

/*
 * Software-mix all active SFX channels into sfx_stream_.
 * Uses int32 accumulator for headroom, then clamps to int16.
 */
void SDL3AudioRenderer::mix_sfx()
{
    if (!sfx_stream_) return;

    /* Check how much is already queued */
    int queued_bytes = SDL_GetAudioStreamQueued(sfx_stream_);
    int queued_frames = queued_bytes / (OUTPUT_CHANNELS * (int)sizeof(int16_t));

    /* Fill up to target buffer */
    while (queued_frames < SFX_TARGET_QUEUED) {
        int frames_to_mix = SFX_MIX_FRAMES;

        /* 32-bit accumulator buffer */
        int32_t mix[SFX_MIX_FRAMES * OUTPUT_CHANNELS];
        memset(mix, 0, sizeof(int32_t) * frames_to_mix * OUTPUT_CHANNELS);

        int active_count = 0;

        for (int ch = 0; ch < NUM_CHANNELS; ch++) {
            if (!channels_[ch].active) continue;

            /* Channel finished mixing — drain remaining buffered audio */
            if (channels_[ch].pos >= channels_[ch].length && channels_[ch].pcm == nullptr) {
                channels_[ch].drain_frames -= frames_to_mix;
                if (channels_[ch].drain_frames <= 0) {
                    channels_[ch].reset();
                }
                continue;
            }

            if (channels_[ch].pos >= channels_[ch].length) {
                /* All data mixed; free PCM but keep active for drain period */
                free(channels_[ch].pcm);
                channels_[ch].pcm = nullptr;
                channels_[ch].drain_frames = SFX_TARGET_QUEUED;
                continue;
            }

            int remaining = channels_[ch].length - channels_[ch].pos;
            int to_mix = (remaining < frames_to_mix) ? remaining : frames_to_mix;
            const int16_t* src = channels_[ch].pcm + channels_[ch].pos * OUTPUT_CHANNELS;

            for (int f = 0; f < to_mix; f++) {
                mix[f * 2]     += src[f * 2];
                mix[f * 2 + 1] += src[f * 2 + 1];
            }

            channels_[ch].pos += to_mix;
            active_count++;
        }

        /* If nothing is playing, push silence to keep the stream alive */
        if (active_count == 0 && queued_frames > 0) {
            break;  /* already have buffered data, no need for silence */
        }

        /* Clamp int32 → int16 (with 5 channels matching the original
         * MAX_SFX, clipping is rare and no headroom shift is needed). */
        int16_t out[SFX_MIX_FRAMES * OUTPUT_CHANNELS];
        for (int i = 0; i < frames_to_mix * OUTPUT_CHANNELS; i++) {
            int32_t s = mix[i] >> SFX_HEADROOM_SHIFT;
            if (s > 32767)  s = 32767;
            if (s < -32768) s = -32768;
            out[i] = (int16_t)s;
        }

        SDL_PutAudioStreamData(sfx_stream_, out,
                               frames_to_mix * OUTPUT_CHANNELS * (int)sizeof(int16_t));
        queued_frames += frames_to_mix;
    }
}

int SDL3AudioRenderer::stream_file(const char* filename, int volume)
{
    if (!device_ || !filename) return 0;

    /* Stop any current music */
    if (music_streaming_) {
        music_streaming_ = false;
        if (music_file_) {
            vqa_close_file(music_file_);
            music_file_ = nullptr;
        }
        music_mem_ = nullptr;
    }

    /*
     * Try MIX archive first (returns memory pointer), then standalone file.
     * Music AUD files are typically inside SCORES.MIX and can't be opened
     * as seekable files — they must be read from the MIX memory blob.
     */
    const void* mix_data = MixFile_Retrieve(filename);
    if (mix_data) {
        const uint8_t* aud_bytes = (const uint8_t*)mix_data;
        if (!AUD_Parse_Header(aud_bytes, 65536, &music_header_)) {
            Audio_Log("Music: bad AUD header in MIX for '%s'", filename);
            return 0;
        }
        music_mem_ = aud_bytes + 12; /* skip AUD header (12 bytes packed) */
        music_mem_offset_ = 0;
        music_file_ = nullptr;
    } else {
        /* Fallback: open as standalone file */
        void* fh = vqa_open_file(filename);
        if (!fh) {
            Audio_Log("Music: cannot open file '%s'", filename);
            return 0;
        }
        music_file_ = (CCFileClass*)fh;
        music_mem_ = nullptr;

        if (ccfile_read(music_file_, &music_header_, sizeof(AUDHeaderType))
            != (int)sizeof(AUDHeaderType)) {
            Audio_Log("Music: cannot read AUD header from '%s'", filename);
            vqa_close_file(music_file_);
            music_file_ = nullptr;
            return 0;
        }
    }

    music_bytes_left_ = (int)music_header_.Size;
    ADPCM_Init(&music_adpcm_);

    int src_rate = music_header_.Rate;

    if (music_.stream) {
        /* Always reuse the existing bound stream — never destroy it while
         * PipeWire's process callback may still be reading from pw_stream.
         * If the sample rate changed, update the stream format in-place via
         * SDL_SetAudioStreamFormat (safe on a live stream) then clear old data. */
        if (music_stream_rate_ != src_rate) {
            SDL_AudioSpec src_spec;
            src_spec.format   = SDL_AUDIO_S16LE;
            src_spec.channels = OUTPUT_CHANNELS;
            src_spec.freq     = src_rate;

            SDL_AudioSpec dst_spec;
            dst_spec.format   = SDL_AUDIO_S16LE;
            dst_spec.channels = OUTPUT_CHANNELS;
            dst_spec.freq     = OUTPUT_RATE;

            SDL_SetAudioStreamFormat(music_.stream, &src_spec, &dst_spec);
            music_stream_rate_ = src_rate;
            Audio_Log("Music: format update (rate=%d) for '%s'", src_rate, filename);
        } else {
            Audio_Log("Music: reusing stream (rate=%d) for '%s'", src_rate, filename);
        }
        SDL_ClearAudioStream(music_.stream);
    } else {
        /* First call: create and bind the music stream */
        SDL_AudioSpec src_spec;
        src_spec.format   = SDL_AUDIO_S16LE;
        src_spec.channels = OUTPUT_CHANNELS;
        src_spec.freq     = src_rate;

        SDL_AudioSpec dst_spec;
        dst_spec.format   = SDL_AUDIO_S16LE;
        dst_spec.channels = OUTPUT_CHANNELS;
        dst_spec.freq     = OUTPUT_RATE;

        SDL_AudioStream* stream = SDL_CreateAudioStream(&src_spec, &dst_spec);
        if (!stream) {
            Audio_Log("Music stream create failed: %s", SDL_GetError());
            if (music_file_) { vqa_close_file(music_file_); music_file_ = nullptr; }
            return 0;
        }
        if (!SDL_BindAudioStream(device_, stream)) {
            Audio_Log("Music stream bind failed: %s", SDL_GetError());
            SDL_DestroyAudioStream(stream);
            if (music_file_) { vqa_close_file(music_file_); music_file_ = nullptr; }
            return 0;
        }
        music_.stream      = stream;
        music_stream_rate_ = src_rate;
        Audio_Log("Music: new stream (rate=%d) for '%s'", src_rate, filename);
    }

    int handle = alloc_handle();

    music_.handle     = handle;
    music_.volume     = volume;
    music_.fade_ticks = 0;
    music_.fade_total = 0;
    music_.fade_start_vol = 0;
    music_.active     = true;
    music_streaming_  = true;

    Audio_Log("Music: playing '%s' (rate=%d comp=%d size=%d vol=%d handle=%d%s)",
              filename, music_header_.Rate, music_header_.Compression,
              music_bytes_left_, volume, handle,
              mix_data ? " MIX" : " file");

    /* Do an initial refill */
    refill_music();

    return handle;
}

/* Read N bytes from the music source (file or memory). Returns bytes read. */
int SDL3AudioRenderer::read_music_bytes(void* buf, int nbytes)
{
    if (nbytes <= 0) return 0;
    if (music_mem_) {
        memcpy(buf, music_mem_ + music_mem_offset_, nbytes);
        music_mem_offset_ += nbytes;
        return nbytes;
    } else if (music_file_) {
        return ccfile_read(music_file_, buf, nbytes);
    }
    return 0;
}

void SDL3AudioRenderer::refill_music()
{
    if (!music_streaming_ || !music_.stream)
        return;
    if (!music_file_ && !music_mem_)
        return;

    /* Refill the stream buffer up to the low-water mark.
     * Cap iterations to avoid CPU spikes during frame hitches. */
    static int16_t s_decoded[MUSIC_DECODE_CHUNK * 2]; /* max decoded samples per chunk */
    static int16_t s_mixed[MUSIC_DECODE_CHUNK * 2 * OUTPUT_CHANNELS];

    for (int refill_iter = 0; refill_iter < 4; refill_iter++) {
        int queued = SDL_GetAudioStreamQueued(music_.stream);
        if (queued > STREAM_LOW_WATER)
            return;

        if (music_bytes_left_ <= 0) {
            Audio_Log("Music: track finished (handle=%d)", music_.handle);
            music_streaming_ = false;
            if (music_file_) {
                vqa_close_file(music_file_);
                music_file_ = nullptr;
            }
            music_mem_ = nullptr;
            /* Flush the stream so SDL drains its internal resampling buffer.
             * Without this, SDL_GetAudioStreamQueued() may never reach 0,
             * and status() will never report the song as finished — blocking
             * the engine's repeat/next-song logic in ThemeClass::AI(). */
            if (music_.stream) SDL_FlushAudioStream(music_.stream);
            return;
        }

        /*
         * SOS CODEC (type 99) AUD files have per-chunk framing:
         *   uint16 compressed_size
         *   uint16 uncompressed_size
         *   uint32 magic (0xDEAF)
         *   <compressed_size bytes of ADPCM data>
         *
         * IMA ADPCM (type 2) and raw (type 0) have no framing — just raw data.
         */
        uint8_t compressed[MUSIC_DECODE_CHUNK];
        int adpcm_bytes = 0;

        if (music_header_.Compression == AUD_COMP_SOS_CODEC) {
            uint8_t chunk_hdr[8];
            int hdr_got = read_music_bytes(chunk_hdr, 8);
            if (hdr_got < 8) {
                music_streaming_ = false;
                if (music_file_) { vqa_close_file(music_file_); music_file_ = nullptr; }
                music_mem_ = nullptr;
                return;
            }
            music_bytes_left_ -= 8;

            uint16_t fsize = chunk_hdr[0] | (chunk_hdr[1] << 8);
            uint16_t dsize = chunk_hdr[2] | (chunk_hdr[3] << 8);
            (void)dsize;

            if (fsize > MUSIC_DECODE_CHUNK) fsize = MUSIC_DECODE_CHUNK;
            if (fsize > music_bytes_left_) fsize = music_bytes_left_;

            int got = read_music_bytes(compressed, fsize);
            if (got <= 0) {
                music_streaming_ = false;
                if (music_file_) { vqa_close_file(music_file_); music_file_ = nullptr; }
                music_mem_ = nullptr;
                return;
            }
            music_bytes_left_ -= got;
            adpcm_bytes = got;

        } else {
            int to_read = MUSIC_DECODE_CHUNK;
            if (to_read > music_bytes_left_) to_read = music_bytes_left_;

            int got = read_music_bytes(compressed, to_read);
            if (got <= 0) {
                music_streaming_ = false;
                if (music_file_) { vqa_close_file(music_file_); music_file_ = nullptr; }
                music_mem_ = nullptr;
                return;
            }
            music_bytes_left_ -= got;
            adpcm_bytes = got;
        }

        /* Decode to PCM using static buffers */
        int16_t* decoded = s_decoded;

        int num_decoded = 0;
        if (music_header_.Compression == AUD_COMP_IMA_ADPCM ||
            music_header_.Compression == AUD_COMP_SOS_CODEC) {
            num_decoded = ADPCM_Decode((const uint8_t*)compressed, decoded,
                                        adpcm_bytes, &music_adpcm_);
        } else if (music_header_.Compression == AUD_COMP_NONE) {
            int sample_count = adpcm_bytes / 2;
            memcpy(decoded, compressed, sample_count * sizeof(int16_t));
            num_decoded = sample_count;
        } else {
            return;
        }

        if (num_decoded <= 0)
            return;

        /* Apply music volume (score_volume scaled by channel volume) */
        int effective_vol = (music_.volume * score_volume_) / 255;

        int src_channels = (music_header_.Flags & AUD_FLAG_STEREO) ? 2 : 1;
        int per_channel_samples = num_decoded;
        if (src_channels == 2) per_channel_samples /= 2;

        int out_size = per_channel_samples * OUTPUT_CHANNELS * sizeof(int16_t);
        int16_t* mixed = s_mixed;

        apply_volume_pan(decoded, mixed, per_channel_samples, src_channels,
                         effective_vol, 0);

        SDL_PutAudioStreamData(music_.stream, mixed, out_size);
    } /* end refill loop */
}

void SDL3AudioRenderer::stop(int handle)
{
    if (handle <= 0) return;

    if (music_.active && music_.handle == handle) {
        Audio_Log("Music: stopped (handle=%d)", handle);
        stop_music_keep_stream();
        return;
    }

    if (vqa_.active && vqa_.handle == handle) {
        stop_vqa_keep_stream();
        return;
    }

    for (int i = 0; i < NUM_CHANNELS; i++) {
        if (channels_[i].active && channels_[i].handle == handle) {
            channels_[i].reset();
            return;
        }
    }
}

void SDL3AudioRenderer::stop_by_pointer(const void* sample_ptr)
{
    if (!sample_ptr) return;

    for (int i = 0; i < NUM_CHANNELS; i++) {
        if (channels_[i].active && channels_[i].sample_ptr == sample_ptr) {
            channels_[i].reset();
        }
    }
}

bool SDL3AudioRenderer::is_pointer_playing(const void* sample_ptr)
{
    if (!sample_ptr) return false;

    for (int i = 0; i < NUM_CHANNELS; i++) {
        if (channels_[i].active && channels_[i].sample_ptr == sample_ptr) {
            return true;   /* still mixing or draining */
        }
    }
    return false;
}

int SDL3AudioRenderer::status(int handle)
{
    if (handle <= 0) return 0;

    if (music_.active && music_.handle == handle) {
        if (music_streaming_) return 1;
        if (music_.stream && SDL_GetAudioStreamQueued(music_.stream) > 0)
            return 1;
        stop_music_keep_stream();
        return 0;
    }

    if (vqa_.active && vqa_.handle == handle) {
        if (vqa_.stream && SDL_GetAudioStreamQueued(vqa_.stream) > 0)
            return 1;
        stop_vqa_keep_stream();
        return 0;
    }

    int slot = find_channel(handle);
    if (slot < 0) return 0;

    if (channels_[slot].pos < channels_[slot].length) {
        return 1;
    }

    channels_[slot].reset();
    return 0;
}

void SDL3AudioRenderer::fade(int handle, int ticks)
{
    if (handle <= 0 || ticks <= 0) return;

    if (music_.active && music_.handle == handle) {
        music_.fade_ticks     = ticks;
        music_.fade_total     = ticks;
        music_.fade_start_vol = music_.volume;
        return;
    }

    if (vqa_.active && vqa_.handle == handle) {
        vqa_.fade_ticks     = ticks;
        vqa_.fade_total     = ticks;
        vqa_.fade_start_vol = vqa_.volume;
        return;
    }

    /* SFX fade: just stop at end — volume is baked into PCM.
     * For proper SFX fade we'd need to scale during mix, which is
     * possible but not needed for C&C's usage patterns. */
    for (int i = 0; i < NUM_CHANNELS; i++) {
        if (channels_[i].active && channels_[i].handle == handle) {
            channels_[i].reset();
            return;
        }
    }
}

void SDL3AudioRenderer::set_score_volume(int volume)
{
    if (volume < 0) volume = 0;
    if (volume > 255) volume = 255;
    if (volume != score_volume_) {
        Audio_Log("Music: score volume %d -> %d", score_volume_, volume);
    }
    score_volume_ = volume;
}

void SDL3AudioRenderer::callback()
{
    /* Retire finished SFX channels */
    for (int i = 0; i < NUM_CHANNELS; i++) {
        if (channels_[i].active && channels_[i].pos >= channels_[i].length) {
            channels_[i].reset();
        }
    }

    /* Software-mix SFX into the single output stream */
    mix_sfx();

    /* Process music fade */
    if (music_.active && music_.fade_ticks > 0) {
        music_.fade_ticks--;
        if (music_.fade_ticks <= 0) {
            Audio_Log("Music: fade complete (handle=%d)", music_.handle);
            if (music_streaming_) {
            }
            stop_music_keep_stream();
        } else {
            /* Scale music volume down linearly */
            music_.volume = (music_.fade_start_vol * music_.fade_ticks)
                            / music_.fade_total;
        }
    }

    /* Process VQA fade */
    if (vqa_.active && vqa_.fade_ticks > 0) {
        vqa_.fade_ticks--;
        if (vqa_.fade_ticks <= 0) {
            stop_vqa_keep_stream();
        }
    }

    /* Refill music stream if needed */
    if (music_streaming_) {
        refill_music();
    }
}

void SDL3AudioRenderer::queue_vqa_audio(const int16_t* pcm16, int num_samples,
                                         int rate, int channels)
{
    if (!device_ || !pcm16 || num_samples <= 0) return;

    SDL_AudioSpec src_spec;
    src_spec.format   = SDL_AUDIO_S16LE;
    src_spec.channels = channels;
    src_spec.freq     = rate;

    SDL_AudioSpec dst_spec;
    dst_spec.format   = SDL_AUDIO_S16LE;
    dst_spec.channels = OUTPUT_CHANNELS;
    dst_spec.freq     = OUTPUT_RATE;

    if (!vqa_.stream) {
        /* First VQA: create and permanently bind the stream */
        SDL_AudioStream* stream = SDL_CreateAudioStream(&src_spec, &dst_spec);
        if (!stream) {
            Audio_Log("VQA stream create failed: %s", SDL_GetError());
            return;
        }
        if (!SDL_BindAudioStream(device_, stream)) {
            Audio_Log("VQA stream bind failed: %s", SDL_GetError());
            SDL_DestroyAudioStream(stream);
            return;
        }
        vqa_.stream = stream;
        Audio_Log("VQA: stream created (rate=%d ch=%d)", rate, channels);
    } else if (!vqa_.active) {
        /* Restarting VQA — update format in-place, never destroy the bound stream */
        SDL_SetAudioStreamFormat(vqa_.stream, &src_spec, &dst_spec);
        SDL_ClearAudioStream(vqa_.stream);
    }

    if (!vqa_.active) {
        vqa_.handle  = alloc_handle();
        vqa_.volume  = 255;
        vqa_.active  = true;
    }

    /* Feed raw PCM directly -- SDL handles format conversion */
    int data_size = num_samples * channels * sizeof(int16_t);
    SDL_PutAudioStreamData(vqa_.stream, pcm16, data_size);
}

void SDL3AudioRenderer::pause_vqa_audio()
{
    /* VQA player should stop calling queue_vqa_audio when paused */
}

void SDL3AudioRenderer::resume_vqa_audio()
{
    /* Symmetric with pause — VQA player resumes feeding data */
}

/* ------------------------------------------------------------------ */
/*  Global instance and C-style API                                    */
/* ------------------------------------------------------------------ */
static SDL3AudioRenderer g_sdl3_audio;

void SDL3_Audio_Init(void)
{
    g_audio_shutdown_done = false;
    audio_log_open();
    if (!SDL_WasInit(SDL_INIT_AUDIO)) {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
            Audio_Log("INIT FAILED: SDL audio subsystem: %s", SDL_GetError());
            return;
        }
    }
    g_sdl3_audio.open_device();
    Audio_Log("Audio init: %d SFX channels, software mixed", NUM_CHANNELS);
}

void SDL3_Audio_Shutdown(void)
{
    if (g_audio_shutdown_done) {
        return;
    }
    g_sdl3_audio.close_device();
    audio_log_close();
    g_audio_shutdown_done = true;
}

AudioRendererInterface* SDL3_Get_Audio_Renderer(void)
{
    return &g_sdl3_audio;
}
