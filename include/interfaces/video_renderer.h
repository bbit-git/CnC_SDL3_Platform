/*
 * VideoRendererInterface — abstract video frame presentation interface.
 * Platform backends (SDL3, Android SurfaceView, etc.) implement this
 * to receive decoded video frames from the VQA decoder.
 */

#ifndef VIDEO_RENDERER_H
#define VIDEO_RENDERER_H

#include <cstdint>

class VideoRendererInterface {
public:
    virtual ~VideoRendererInterface() = default;

    /*
     * Present an 8-bit indexed frame with a 6-bit VGA palette.
     *
     * pixels  — row-major 8-bit indexed pixel data
     * width   — frame width in pixels
     * height  — frame height in pixels
     * palette — 768 bytes (256 entries × 3 RGB, 6-bit values 0-63)
     */
    virtual void present_frame(const uint8_t* pixels, int width, int height,
                               const uint8_t* palette) = 0;

    /*
     * Poll for user input. Returns true if playback should be aborted
     * (key press, mouse click, window close, etc.).
     */
    virtual bool poll_abort() = 0;

    /*
     * Get current time in milliseconds (for frame timing).
     */
    virtual uint64_t get_ticks_ms() = 0;

    /*
     * Delay for the given number of milliseconds.
     */
    virtual void delay_ms(uint32_t ms) = 0;

    /*
     * Called when playback starts/stops (for suppressing other rendering).
     */
    virtual void on_playback_start() {}
    virtual void on_playback_stop() {}
};

#endif /* VIDEO_RENDERER_H */
