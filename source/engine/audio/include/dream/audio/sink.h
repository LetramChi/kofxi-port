// Audio output (WP2.5).
//
// The AICA produces one stereo sample per 44.1 kHz tick of the guest's virtual clock. The host's
// sound device consumes samples on its own real clock and never waits. Those two clocks are not the
// same clock, and everything awkward about audio output follows from that: run the guest faster
// than real time and samples pile up, slower and the device runs dry.
//
// This is deliberately a queue and not a resampler. The launcher already paces the guest against
// the wall clock in windowed mode, so the two rates agree to within the jitter of a frame; the sink
// only has to absorb that jitter and say plainly when it could not. A title that needs more than
// that will show up as a non-zero dropped or starved count, which is the signal to do something
// cleverer rather than a reason to do it now.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct SDL_AudioStream;

namespace dream::audio {

class Sink {
public:
    Sink() = default;
    ~Sink();
    Sink(const Sink&) = delete;
    Sink& operator=(const Sink&) = delete;

    // Opens the default playback device as 16-bit stereo at `rate`. False with error() set when
    // there is no device, which is an ordinary outcome on a build machine and not a failure worth
    // stopping a run for.
    bool open(unsigned rate = 44100);
    void close();
    bool is_open() const noexcept { return stream_ != nullptr; }

    // One stereo sample from the AICA. Buffered until a block is worth sending.
    void push(std::int16_t left, std::int16_t right);
    // Pausa limpia mientras el juego se congela a proposito (cambio de pantalla completa): el
    // dispositivo se detiene con lo que tiene en cola, lo que llega mientras tanto se descarta y
    // release() retoma desde ahi, sin quedarse sin muestras ni sumar retraso.
    void hold();
    void release();
    bool held() const noexcept { return held_; }
    // Guarda: primer campo del objeto. En la base 8 algo pisaba los primeros bytes del Sink (el
    // contador de pausas salia con valores al azar). Nada la escribe a proposito; push() la revisa y
    // anota cuando cambia, y KOFXI_WATCH_SINK=1 pone un punto de parada de hardware sobre ella.
    static constexpr std::uint64_t kGuard = 0x5AFE5AFE5AFE5AFEull;
    std::uint64_t guard = kGuard;
    std::uint64_t guard_bad_value = 0, guard_bad_at = 0;  // muestra (pushed) en que se vio alterada
    std::uint64_t holds = 0, held_dropped = 0;
    // Sends whatever is buffered, whether or not it fills a block. For the end of a run.
    void flush();
    // 9.13 (TRAINING > SPEED): el sonido se toca a esta velocidad (0.25 a 1.0), mas lento y mas grave, al
    // ritmo del juego lento. Se combina con el ajuste de ritmo.
    void set_speed(double speed);
    double speed() const noexcept { return speed_; }

    // How many samples the device still has to play. The launcher uses it to tell "the guest is
    // ahead" from "the guest is behind" when it reports.
    unsigned queued_samples() const;

    // How full the queue is allowed to get before samples are dropped. Roughly a fifth of a second
    // at 44.1 kHz: enough to ride out a slow frame, short enough that sound stays in step with the
    // picture.
    unsigned high_water = 8192;

    std::uint64_t pushed = 0, dropped = 0, blocks = 0;
    // Veces que el dispositivo se quedo sin muestras antes del siguiente bloque (corte audible),
    // y la cola mas baja vista despues de arrancar (cuanto margen quedo).
    std::uint64_t starved = 0;
    unsigned min_queued = ~0u;
    // Colchon objetivo: el dispositivo arranca (y vuelve a arrancar tras un corte) solo cuando hay
    // al menos esta cantidad de muestras en cola, para que un cuadro lento no lo deje sin sonido.
    // KOFXI_AUDIO_MS lo cambia (por defecto 60 ms).
    unsigned target_queued = 2646;
    // Tiempo del juego (muestras empujadas) en que ocurrio cada corte, para ubicarlo en un cuadro.
    std::vector<std::uint64_t> starve_at;
    // Ajuste fino del ritmo (fase 9.5, como el "dynamic rate control" de RetroArch): el dispositivo toca
    // un poco mas lento (hasta 2%) cuando la cola baja del punto medio y un poco mas rapido (hasta 0.5%)
    // cuando sube. Tapa los cuadros alargados de la red y la diferencia entre el reloj del juego y el de
    // la tarjeta de sonido sin cortes. KOFXI_AUDIO_DRC=0 lo apaga.
    bool drc = true;
    double drc_ratio = 1.0, drc_min = 1.0, drc_max = 1.0;
    std::uint64_t drc_slow_blocks = 0, drc_big_blocks = 0, drc_steady_blocks = 0;
    // Medido solo con el sonido ya en marcha (desde 0.5 s despues de cada arranque del dispositivo):
    // lo que pasa al volver de un tramo mudo no cuenta como juego.
    double drc_steady_min = 1.0;
    unsigned steady_min_queued = ~0u;
    std::uint64_t since_resume = 0;
    const std::string& error() const noexcept { return error_; }

private:
    static constexpr std::size_t kBlockFrames = 512;  // stereo frames per send

    SDL_AudioStream* stream_ = nullptr;
    bool buffering_ = true;
    bool held_ = false;  // dispositivo en pausa hasta juntar target_queued
    std::uint64_t last_block_ms_ = 0;  // reloj real del ultimo bloque (para distinguir pausas)
    std::vector<std::int16_t> block_;
    unsigned rate_ = 44100;
    double speed_ = 1.0;
    std::string error_;
};

}  // namespace dream::audio
