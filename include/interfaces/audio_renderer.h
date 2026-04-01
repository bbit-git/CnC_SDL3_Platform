/*
 * AudioRendererInterface -- abstract audio playback interface.
 * Platform backends (SDL3, Android OpenSL/AAudio, etc.) implement this
 * to provide sample playback, streaming, and mixing.
 */

#ifndef AUDIO_RENDERER_H
#define AUDIO_RENDERER_H

#include <cstdint>

class AudioRendererInterface {
public:
    virtual ~AudioRendererInterface() = default;

    /*
     * Play a one-shot sample from memory.
     *
     * pcm16     -- signed 16-bit PCM data (mono or stereo per channels)
     * num_samples -- number of samples (per channel)
     * rate      -- sample rate in Hz
     * channels  -- 1 (mono) or 2 (stereo)
     * priority  -- 0-255, higher = more important
     * volume    -- 0-255
     * pan       -- -32767 (left) to +32767 (right), 0 = center
     *
     * Returns a handle (>0) for tracking, or 0 on failure.
     */
    virtual int play_sample(const int16_t* pcm16, int num_samples,
                            int rate, int channels,
                            int priority, int volume, int pan,
                            const void* source_ptr = nullptr) = 0;

    /*
     * Stream audio from a file (for music).
     * The renderer is responsible for reading/decoding the file.
     *
     * filename -- AUD file to stream
     * volume   -- 0-255
     *
     * Returns a handle (>0), or 0 on failure.
     */
    virtual int stream_file(const char* filename, int volume) = 0;

    /* Stop a playing sample/stream by handle. */
    virtual void stop(int handle) = 0;

    /* Stop playback associated with a specific memory pointer (for speech). */
    virtual void stop_by_pointer(const void* sample_ptr) = 0;

    /* Check if a specific sample pointer is still playing. */
    virtual bool is_pointer_playing(const void* sample_ptr) = 0;

    /* Get playback status of a handle (0 = stopped, non-zero = playing). */
    virtual int status(int handle) = 0;

    /* Fade a handle to silence over 'ticks' game ticks (~60Hz). */
    virtual void fade(int handle, int ticks) = 0;

    /* Set master volume for music (0-255). */
    virtual void set_score_volume(int volume) = 0;

    /* Per-tick maintenance (fade processing, buffer refill, etc.). */
    virtual void callback() = 0;

    /*
     * Queue raw PCM audio (for VQA movie audio).
     * pcm16      -- signed 16-bit PCM data
     * num_samples -- number of samples (per channel)
     * rate       -- sample rate in Hz
     * channels   -- 1 or 2
     */
    virtual void queue_vqa_audio(const int16_t* pcm16, int num_samples,
                                 int rate, int channels) = 0;

    /* Pause/resume VQA audio (for game pause during movies). */
    virtual void pause_vqa_audio() = 0;
    virtual void resume_vqa_audio() = 0;
};

#endif /* AUDIO_RENDERER_H */
