#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <string>

namespace sdl {

// Core SDL2 ABI-stable constants
constexpr uint32_t INIT_AUDIO  = 0x00000010u;
constexpr uint32_t INIT_VIDEO  = 0x00000020u;
constexpr uint32_t INIT_EVENTS = 0x00004000u;

constexpr int WINDOWPOS_CENTERED = 0x2FFF0000;

constexpr uint32_t WINDOW_SHOWN     = 0x00000004u;
constexpr uint32_t WINDOW_RESIZABLE = 0x00000020u;

constexpr uint32_t RENDERER_SOFTWARE     = 0x00000001u;
constexpr uint32_t RENDERER_ACCELERATED  = 0x00000002u;
constexpr uint32_t RENDERER_PRESENTVSYNC = 0x00000004u;

constexpr uint32_t PIXELFORMAT_ARGB8888  = 0x16362004u;
constexpr int TEXTUREACCESS_STREAMING    = 1;

constexpr uint32_t EVENT_QUIT            = 0x100u;
constexpr uint32_t EVENT_KEYDOWN         = 0x300u;
constexpr uint32_t EVENT_KEYUP           = 0x301u;
constexpr uint32_t EVENT_MOUSEBUTTONDOWN = 0x401u;

constexpr uint8_t BUTTON_LEFT = 1;

// SDL_Keycode values
constexpr int32_t KEY_RETURN = '\r';
constexpr int32_t KEY_ESCAPE = 27;
constexpr int32_t KEY_SPACE  = ' ';
constexpr int32_t KEY_C      = 'c';
constexpr int32_t KEY_M      = 'm';
constexpr int32_t KEY_P      = 'p';
constexpr int32_t KEY_R      = 'r';
constexpr int32_t KEY_T      = 't';
constexpr int32_t KEY_W      = 'w';
constexpr int32_t KEY_UP     = (1 << 30) | 82; // SDLK_UP = SDL_SCANCODE_TO_KEYCODE(82)

constexpr uint16_t AUDIO_S16LSB = 0x8010u;

struct Window;
struct Renderer;
struct Texture;

struct Rect {
    int x, y, w, h;
};

struct Keysym {
    int32_t scancode;
    int32_t sym;
    uint16_t mod;
    uint32_t unused;
};

struct KeyboardEvent {
    uint32_t type;
    uint32_t timestamp;
    uint32_t windowID;
    uint8_t state;
    uint8_t repeat;
    uint8_t padding2;
    uint8_t padding3;
    Keysym keysym;
};

struct MouseButtonEvent {
    uint32_t type;
    uint32_t timestamp;
    uint32_t windowID;
    uint32_t which;
    uint8_t button;
    uint8_t state;
    uint8_t clicks;
    uint8_t padding1;
    int32_t x;
    int32_t y;
};

union Event {
    uint32_t type;
    KeyboardEvent key;
    MouseButtonEvent button;
    uint8_t padding[64];
};

using AudioCallback = void (*)(void* userdata, uint8_t* stream, int len);

struct AudioSpec {
    int freq;
    uint16_t format;
    uint8_t channels;
    uint8_t silence;
    uint16_t samples;
    uint16_t padding;
    uint32_t size;
    AudioCallback callback;
    void* userdata;
};

using AudioDeviceID = uint32_t;

struct Api {
    void* handle = nullptr;

    int (*Init)(uint32_t flags) = nullptr;
    void (*Quit)() = nullptr;
    const char* (*GetError)() = nullptr;
    int (*SetHint)(const char* name, const char* value) = nullptr;

    Window* (*CreateWindow)(const char* title, int x, int y, int w, int h, uint32_t flags) = nullptr;
    void (*DestroyWindow)(Window* window) = nullptr;

    Renderer* (*CreateRenderer)(Window* window, int index, uint32_t flags) = nullptr;
    void (*DestroyRenderer)(Renderer* renderer) = nullptr;
    int (*RenderSetLogicalSize)(Renderer* renderer, int w, int h) = nullptr;
    int (*SetRenderDrawColor)(Renderer* renderer, uint8_t r, uint8_t g, uint8_t b, uint8_t a) = nullptr;
    int (*RenderClear)(Renderer* renderer) = nullptr;
    int (*RenderCopy)(Renderer* renderer, Texture* texture, const Rect* srcrect, const Rect* dstrect) = nullptr;
    void (*RenderPresent)(Renderer* renderer) = nullptr;

    Texture* (*CreateTexture)(Renderer* renderer, uint32_t format, int access, int w, int h) = nullptr;
    void (*DestroyTexture)(Texture* texture) = nullptr;
    int (*UpdateTexture)(Texture* texture, const Rect* rect, const void* pixels, int pitch) = nullptr;

    int (*PollEvent)(Event* event) = nullptr;

    uint64_t (*GetPerformanceCounter)() = nullptr;
    uint64_t (*GetPerformanceFrequency)() = nullptr;
    void (*Delay)(uint32_t ms) = nullptr;

    AudioDeviceID (*OpenAudioDevice)(const char* device, int iscapture, const AudioSpec* desired, AudioSpec* obtained, int allowed_changes) = nullptr;
    void (*PauseAudioDevice)(AudioDeviceID dev, int pause_on) = nullptr;
    int (*QueueAudio)(AudioDeviceID dev, const void* data, uint32_t len) = nullptr;
    void (*ClearQueuedAudio)(AudioDeviceID dev) = nullptr;
    uint32_t (*GetQueuedAudioSize)(AudioDeviceID dev) = nullptr;
    void (*CloseAudioDevice)(AudioDeviceID dev) = nullptr;

    ~Api() {
        if (handle) {
            dlclose(handle);
            handle = nullptr;
        }
    }

    bool load(std::string& err) {
        const char* candidates[] = {
            "libSDL2-2.0.so.0",
            "libSDL2.so",
            "/usr/lib/x86_64-linux-gnu/libSDL2-2.0.so.0",
            "/usr/lib/libSDL2-2.0.so.0",
            "/usr/local/lib/libSDL2-2.0.so.0"
        };

        for (const char* path : candidates) {
            handle = dlopen(path, RTLD_NOW | RTLD_LOCAL);
            if (handle) break;
        }
        if (!handle) {
            err = std::string("Could not load SDL2 shared library (libSDL2-2.0.so.0): ") +
                  (dlerror() ? dlerror() : "unknown error");
            return false;
        }

        auto sym = [&](auto& fn, const char* name) -> bool {
            void* p = dlsym(handle, name);
            if (!p) {
                err = std::string("Missing SDL2 symbol: ") + name;
                return false;
            }
            std::memcpy(&fn, &p, sizeof(p));
            return true;
        };

        return sym(Init, "SDL_Init") &&
               sym(Quit, "SDL_Quit") &&
               sym(GetError, "SDL_GetError") &&
               sym(SetHint, "SDL_SetHint") &&
               sym(CreateWindow, "SDL_CreateWindow") &&
               sym(DestroyWindow, "SDL_DestroyWindow") &&
               sym(CreateRenderer, "SDL_CreateRenderer") &&
               sym(DestroyRenderer, "SDL_DestroyRenderer") &&
               sym(RenderSetLogicalSize, "SDL_RenderSetLogicalSize") &&
               sym(SetRenderDrawColor, "SDL_SetRenderDrawColor") &&
               sym(RenderClear, "SDL_RenderClear") &&
               sym(RenderCopy, "SDL_RenderCopy") &&
               sym(RenderPresent, "SDL_RenderPresent") &&
               sym(CreateTexture, "SDL_CreateTexture") &&
               sym(DestroyTexture, "SDL_DestroyTexture") &&
               sym(UpdateTexture, "SDL_UpdateTexture") &&
               sym(PollEvent, "SDL_PollEvent") &&
               sym(GetPerformanceCounter, "SDL_GetPerformanceCounter") &&
               sym(GetPerformanceFrequency, "SDL_GetPerformanceFrequency") &&
               sym(Delay, "SDL_Delay") &&
               sym(OpenAudioDevice, "SDL_OpenAudioDevice") &&
               sym(PauseAudioDevice, "SDL_PauseAudioDevice") &&
               sym(QueueAudio, "SDL_QueueAudio") &&
               sym(ClearQueuedAudio, "SDL_ClearQueuedAudio") &&
               sym(GetQueuedAudioSize, "SDL_GetQueuedAudioSize") &&
               sym(CloseAudioDevice, "SDL_CloseAudioDevice");
    }
};

} // namespace sdl
