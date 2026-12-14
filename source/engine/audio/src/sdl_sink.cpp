// See sink.h.
#include "dream/audio/sink.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace dream::audio {

Sink::~Sink() {
    close();
}

bool Sink::open(unsigned rate) {
    close();
    rate_ = rate;
    // SDL_Init is safe to call again when the window has already initialised the video subsystem;
    // each subsystem is counted separately.
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        error_ = std::string("SDL_InitSubSystem(audio): ") + SDL_GetError();
        return false;
    }
    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq = static_cast<int>(rate);
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (!stream_) {
        error_ = std::string("SDL_OpenAudioDeviceStream: ") + SDL_GetError();
        return false;
    }
    // A device opened this way starts paused; it stays paused until the cushion is full (push()).
    if (const char* ms = std::getenv("KOFXI_AUDIO_MS"); ms && *ms) {
        const long v = std::strtol(ms, nullptr, 10);
        if (v >= 10 && v <= 300) target_queued = static_cast<unsigned>(v * static_cast<long>(rate) / 1000);
    }
    if (const char* d = std::getenv("KOFXI_AUDIO_DRC"); d && *d == '0') drc = false;
    buffering_ = true;
    block_.reserve(kBlockFrames * 2);
    return true;
}

void Sink::close() {
    if (stream_) {
        SDL_DestroyAudioStream(stream_);
        stream_ = nullptr;
    }
    block_.clear();
}

unsigned Sink::queued_samples() const {
    if (!stream_)
        return 0;
    const int bytes = SDL_GetAudioStreamQueued(stream_);
    if (bytes <= 0)
        return 0;
    return static_cast<unsigned>(bytes) / 4u;  // 16-bit stereo
}

void Sink::set_speed(double speed) {
    speed_ = std::clamp(speed, 0.25, 1.0);
    if (stream_) SDL_SetAudioStreamFrequencyRatio(stream_, static_cast<float>((buffering_ ? 1.0 : drc_ratio) * speed_));
}

void Sink::push(std::int16_t left, std::int16_t right) {
    if (!stream_)
        return;
    block_.push_back(left);
    block_.push_back(right);
    ++pushed;
    if (block_.size() < kBlockFrames * 2)
        return;
    if (guard != kGuard && guard_bad_at == 0) {
        guard_bad_value = guard;
        guard_bad_at = pushed;
    }
    if (held_) {
        held_dropped += kBlockFrames;
        block_.clear();
        return;
    }
    // The guest is ahead of the device: throw this block away rather than let the delay between
    // what is on screen and what is heard grow without limit. Dropping is audible once, whereas a
    // queue that only grows is audible for the rest of the run.
    const unsigned queued = queued_samples();
    if (queued > high_water) {
        dropped += kBlockFrames;
        block_.clear();
        return;
    }
    if (!buffering_) {
        // Una cola vacia significa que el dispositivo termino de tocar todo: se pausa y se vuelve a
        // juntar el colchon, un solo silencio corto en vez de cortes seguidos.
        const std::uint64_t now_ms = SDL_GetTicks();
        // Mas de 250 ms sin bloques es el juego en pausa (menu F2, ventana minimizada): la cola se
        // vacia sin que sea un corte, asi que no se cuenta.
        const bool paused = last_block_ms_ != 0 && now_ms - last_block_ms_ > static_cast<std::uint64_t>(250.0 / speed_);
        if (paused) since_resume = 0;  // vuelve de una pausa: tampoco cuenta como juego en marcha
        // SDL deja unas pocas muestras en el remuestreador cuando el ajuste de ritmo no es 1.0 (la cola
        // queda en 7 y nunca llega a 0, pruebas 5b-5d): eso tambien es una cola vacia. Antes, al volver de un
        // tramo mudo, el dispositivo seguia tocando sin colchon y el ajuste tardaba ~4 s en reponerlo.
        if (queued < 64 || paused) {
            if (!paused) {
                ++starved;
                if (starve_at.size() < 64) starve_at.push_back(pushed);
            }
            SDL_PauseAudioStreamDevice(stream_);
            buffering_ = true;
            drc_ratio = 1.0;  // se vuelve a partir con el colchon lleno, sin ajuste heredado
            SDL_SetAudioStreamFrequencyRatio(stream_, static_cast<float>(speed_));
        } else {
            if (queued < min_queued) min_queued = queued;
            if (since_resume > 43 && queued < steady_min_queued) steady_min_queued = queued;
        }
        ++since_resume;
    }
    last_block_ms_ = SDL_GetTicks();
    if (drc && !buffering_) {
        // Punto medio: el colchon mas un bloque (donde se asienta la cola cuando todo va a ritmo).
        const double mid = static_cast<double>(target_queued + kBlockFrames);
        const double err = (static_cast<double>(queued) - mid) / mid;
        const double want = 1.0 + std::clamp(err * 0.05, -0.02, 0.005);
        drc_ratio += (want - drc_ratio) * 0.25;  // suave: unos 4 bloques (45 ms) para llegar
        SDL_SetAudioStreamFrequencyRatio(stream_, static_cast<float>(drc_ratio * speed_));
        drc_min = std::min(drc_min, drc_ratio);
        drc_max = std::max(drc_max, drc_ratio);
        if (since_resume > 43) {
            ++drc_steady_blocks;
            if (drc_ratio < 0.999) ++drc_slow_blocks;
            if (drc_ratio < 0.995) ++drc_big_blocks;
            drc_steady_min = std::min(drc_steady_min, drc_ratio);
        }
    }
    flush();
    if (buffering_ && queued_samples() >= target_queued) {
        SDL_ResumeAudioStreamDevice(stream_);
        buffering_ = false;
        since_resume = 0;
    }
    // Diagnostic only: shows whether the queue drifts upwards (the guest producing faster than the
    // device consumes) or oscillates around the watermark. Not an acceptance mechanism.
    static std::FILE* trace = [] {
        const char* path = std::getenv("KOFXI_AUDIO_QUEUE_TRACE");
        if (!path || !*path) return static_cast<std::FILE*>(nullptr);
        std::FILE* file = std::fopen(path, "w");
        if (file)
            std::fputs("block,queued_samples,pushed,dropped\n", file);
        return file;
    }();
    if (trace) {
        std::fprintf(trace, "%llu,%u,%llu,%llu\n", static_cast<unsigned long long>(blocks),
                     queued_samples(), static_cast<unsigned long long>(pushed),
                     static_cast<unsigned long long>(dropped));
        if (blocks % 256 == 0) std::fflush(trace);
    }
}

void Sink::hold() {
    if (!stream_ || held_)
        return;
    SDL_PauseAudioStreamDevice(stream_);
    held_ = true;
    buffering_ = true;
    ++holds;
}

void Sink::release() {
    if (!stream_ || !held_)
        return;
    held_ = false;
    last_block_ms_ = 0;  // la pausa no es un corte
    if (queued_samples() >= target_queued) {
        SDL_ResumeAudioStreamDevice(stream_);
        buffering_ = false;
    }
}

void Sink::flush() {
    if (!stream_ || block_.empty())
        return;
    SDL_PutAudioStreamData(stream_, block_.data(),
                           static_cast<int>(block_.size() * sizeof(std::int16_t)));
    ++blocks;
    block_.clear();
}

}  // namespace dream::audio
