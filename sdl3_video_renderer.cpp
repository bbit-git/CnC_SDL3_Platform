/*
 * SDL3 implementation of VideoRendererInterface for VQA playback.
 * Converts 8-bit indexed frames to RGBA and presents via SDL3 renderer.
 * Falls back to GL when SDL_Renderer is unavailable (render bridge build).
 */

#include <SDL3/SDL.h>
#include <cstring>
#include <cstdlib>
#include "video_renderer.h"
#include "vqa_decoder.h"

#ifdef USE_RENDER_BRIDGE
#include <GLES2/gl2.h>
#endif

/* SDL globals from td_sdl_entry.cpp */
extern SDL_Window*   g_window;
extern SDL_Renderer* g_renderer;
extern SDL_Texture*  g_texture;
extern bool          g_vqa_playing;

class SDL3VideoRenderer : public VideoRendererInterface {
    uint32_t*    rgba_;
    SDL_Texture* vqa_texture_;  /* dedicated texture at VQA native resolution */
    int          vqa_w_, vqa_h_;
    uint64_t     playback_start_ms_;

public:
    SDL3VideoRenderer() : rgba_(nullptr), vqa_texture_(nullptr), vqa_w_(0), vqa_h_(0), playback_start_ms_(0) {}
    ~SDL3VideoRenderer() override {
        free(rgba_);
        if (vqa_texture_) SDL_DestroyTexture(vqa_texture_);
    }

    void present_frame(const uint8_t* pixels, int width, int height,
                       const uint8_t* palette) override {
#ifdef USE_RENDER_BRIDGE
        if (!g_renderer) {
            present_frame_gl(pixels, width, height, palette);
            return;
        }
#endif
        if (!g_renderer) return;

        /* Create/recreate texture if VQA resolution changed */
        if (!vqa_texture_ || vqa_w_ != width || vqa_h_ != height) {
            if (vqa_texture_) SDL_DestroyTexture(vqa_texture_);
            vqa_texture_ = SDL_CreateTexture(g_renderer,
                SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING,
                width, height);
            vqa_w_ = width;
            vqa_h_ = height;
            free(rgba_);
            rgba_ = (uint32_t*)calloc(width * height, 4);
        }
        if (!vqa_texture_ || !rgba_) return;

        /* Convert indexed to RGBA */
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                uint8_t idx = pixels[y * width + x];
                uint8_t r = palette[idx * 3 + 0] << 2;
                uint8_t g = palette[idx * 3 + 1] << 2;
                uint8_t b = palette[idx * 3 + 2] << 2;
                rgba_[y * width + x] =
                    (0xFFu << 24) | (b << 16) | (g << 8) | r;
            }
        }

        /* Upload to VQA-sized texture and render with correct aspect ratio.
         * Scale to fit the logical presentation (ScreenWidth x ScreenHeight)
         * maintaining the VQA's native aspect ratio, centered vertically. */
        SDL_UpdateTexture(vqa_texture_, nullptr, rgba_, width * 4);
        SDL_RenderClear(g_renderer);

        /* Calculate destination rect preserving aspect ratio.
         * Get the logical presentation size from the renderer. */
        int scr_w = 0, scr_h = 0;
        SDL_GetRenderLogicalPresentation(g_renderer, &scr_w, &scr_h, nullptr);
        if (scr_w <= 0 || scr_h <= 0) { scr_w = 640; scr_h = 400; }

        float vqa_aspect = (float)width / (float)height;
        float scr_aspect = (float)scr_w / (float)scr_h;
        SDL_FRect dst;
        if (vqa_aspect > scr_aspect) {
            dst.w = (float)scr_w;
            dst.h = dst.w / vqa_aspect;
            dst.x = 0;
            dst.y = ((float)scr_h - dst.h) / 2.0f;
        } else {
            dst.h = (float)scr_h;
            dst.w = dst.h * vqa_aspect;
            dst.x = ((float)scr_w - dst.w) / 2.0f;
            dst.y = 0;
        }
        SDL_RenderTexture(g_renderer, vqa_texture_, nullptr, &dst);
        SDL_RenderPresent(g_renderer);
    }

    bool poll_abort() override {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT) exit(0);
            if (ev.type == SDL_EVENT_KEY_DOWN) {
                /* Alt+Enter toggles fullscreen during VQA playback */
                if (ev.key.scancode == SDL_SCANCODE_RETURN &&
                    (ev.key.mod & SDL_KMOD_ALT)) {
                    if (g_window) {
                        Uint32 flags = SDL_GetWindowFlags(g_window);
                        SDL_SetWindowFullscreen(g_window,
                            (flags & SDL_WINDOW_FULLSCREEN) ? false : true);
                    }
                    continue;
                }
                if (ev.key.scancode == SDL_SCANCODE_ESCAPE ||
                    ev.key.scancode == SDL_SCANCODE_AC_BACK)
                    return true;
            }
        }
        return false;
    }

    uint64_t get_ticks_ms() override { return SDL_GetTicks(); }
    void delay_ms(uint32_t ms) override { SDL_Delay(ms); }

#ifdef USE_RENDER_BRIDGE
    GLuint gl_vqa_tex_ = 0;
    int    gl_vqa_w_ = 0, gl_vqa_h_ = 0;

    void present_frame_gl(const uint8_t* pixels, int width, int height,
                           const uint8_t* palette) {
        if (!g_window) return;

        // Ensure RGBA buffer
        if (!rgba_ || vqa_w_ != width || vqa_h_ != height) {
            free(rgba_);
            rgba_ = (uint32_t*)calloc(width * height, 4);
            vqa_w_ = width;
            vqa_h_ = height;
        }
        if (!rgba_) return;

        // Convert indexed → RGBA
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                uint8_t idx = pixels[y * width + x];
                uint8_t r = palette[idx * 3 + 0] << 2;
                uint8_t g = palette[idx * 3 + 1] << 2;
                uint8_t b = palette[idx * 3 + 2] << 2;
                rgba_[y * width + x] = (0xFFu << 24) | (b << 16) | (g << 8) | r;
            }
        }

        // Create/update GL texture
        if (!gl_vqa_tex_ || gl_vqa_w_ != width || gl_vqa_h_ != height) {
            if (gl_vqa_tex_) glDeleteTextures(1, &gl_vqa_tex_);
            glGenTextures(1, &gl_vqa_tex_);
            glBindTexture(GL_TEXTURE_2D, gl_vqa_tex_);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
                         GL_RGBA, GL_UNSIGNED_BYTE, rgba_);
            gl_vqa_w_ = width;
            gl_vqa_h_ = height;
        } else {
            glBindTexture(GL_TEXTURE_2D, gl_vqa_tex_);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height,
                            GL_RGBA, GL_UNSIGNED_BYTE, rgba_);
        }

        // Render fullscreen quad with aspect ratio preservation
        int win_w = 0, win_h = 0;
        SDL_GetWindowSizeInPixels(g_window, &win_w, &win_h);
        glViewport(0, 0, win_w, win_h);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Simple passthrough: use GL fixed function or a minimal shader
        // For simplicity, draw textured quad without a shader program
        // (GL ES 2.0 requires shaders, but the palette shader from gl_present
        //  should still be bound — use it in passthrough mode)
        // Actually, just use glBlitFramebuffer alternative:
        // Upload as texture and draw a simple quad

        // Compute letterbox rect
        float vqa_aspect = (float)width / (float)height;
        float win_aspect = (float)win_w / (float)win_h;
        float dx, dy, dw, dh;
        if (vqa_aspect > win_aspect) {
            dw = 2.0f;
            dh = 2.0f * win_aspect / vqa_aspect;
            dx = -1.0f;
            dy = -dh / 2.0f;
        } else {
            dh = 2.0f;
            dw = 2.0f * vqa_aspect / win_aspect;
            dx = -dw / 2.0f;
            dy = -1.0f;
        }

        // Minimal RGBA quad (no shader — use raw GL ES 2.0)
        // We need a shader. Use the one from gl_present if available.
        // Fallback: skip VQA rendering if no shader.
        // For now, just swap to show the cleared screen + texture via a hack:
        // Enable texturing and draw a simple quad using vertex arrays
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        float verts[] = {
            dx,      dy,       0.0f, 1.0f,
            dx + dw, dy,       1.0f, 1.0f,
            dx,      dy + dh,  0.0f, 0.0f,
            dx + dw, dy + dh,  1.0f, 0.0f,
        };

        // Use program 0 won't work in ES 2.0. Use the currently bound program.
        // The palette shader expects u_indexed + u_palette, but we have RGBA.
        // The RGBA data will look wrong through the palette shader.
        // Better: compile a simple RGBA shader here.
        static GLuint vqa_prog = 0;
        if (!vqa_prog) {
            const char* vs = "attribute vec2 a_pos; attribute vec2 a_uv; varying vec2 v_uv;"
                             "void main() { gl_Position = vec4(a_pos, 0.0, 1.0); v_uv = a_uv; }";
            const char* fs = "precision mediump float; varying vec2 v_uv; uniform sampler2D u_tex;"
                             "void main() { gl_FragColor = texture2D(u_tex, v_uv); }";
            GLuint v = glCreateShader(GL_VERTEX_SHADER);
            glShaderSource(v, 1, &vs, nullptr); glCompileShader(v);
            GLuint f = glCreateShader(GL_FRAGMENT_SHADER);
            glShaderSource(f, 1, &fs, nullptr); glCompileShader(f);
            vqa_prog = glCreateProgram();
            glAttachShader(vqa_prog, v); glAttachShader(vqa_prog, f);
            glBindAttribLocation(vqa_prog, 0, "a_pos");
            glBindAttribLocation(vqa_prog, 1, "a_uv");
            glLinkProgram(vqa_prog);
            glDeleteShader(v); glDeleteShader(f);
        }

        glUseProgram(vqa_prog);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, gl_vqa_tex_);
        glUniform1i(glGetUniformLocation(vqa_prog, "u_tex"), 0);

        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, &verts[0]);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, &verts[2]);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glDisableVertexAttribArray(0);
        glDisableVertexAttribArray(1);

        SDL_GL_SwapWindow(g_window);
    }
#endif

    void on_playback_start() override { g_vqa_playing = true; playback_start_ms_ = SDL_GetTicks(); }
    void on_playback_stop() override  {
        g_vqa_playing = false;
        /* Clean up VQA texture so game rendering uses its own texture */
        if (vqa_texture_) {
            SDL_DestroyTexture(vqa_texture_);
            vqa_texture_ = nullptr;
            vqa_w_ = vqa_h_ = 0;
        }
        free(rgba_);
        rgba_ = nullptr;
    }
};

/* Singleton instance */
static SDL3VideoRenderer g_sdl3_video_renderer;

/* Called at startup to wire up the VQA decoder to SDL3 */
void VQA_Init_SDL3_Renderer(void) {
    VQA_Set_Video_Renderer(&g_sdl3_video_renderer);
}
