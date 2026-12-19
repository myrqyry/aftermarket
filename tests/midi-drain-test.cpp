#include "midi-control.h"

#include <alsa/asoundlib.h>
#include <cerrno>
#include <iostream>

namespace {
int remaining;
int terminal;
int drops;
snd_seq_event_t event{};
int token;
}

// Exercise the production drain loop without requiring an ALSA device in CI.
extern "C" int __wrap_snd_seq_open(snd_seq_t **seq, const char *, int, int)
{
    *seq = reinterpret_cast<snd_seq_t *>(&token);
    return 0;
}
extern "C" int __wrap_snd_seq_set_client_name(snd_seq_t *, const char *) { return 0; }
extern "C" int __wrap_snd_seq_create_simple_port(snd_seq_t *, const char *, unsigned, unsigned) { return 0; }
extern "C" int __wrap_snd_seq_close(snd_seq_t *) { return 0; }
extern "C" int __wrap_snd_seq_free_event(snd_seq_event_t *) { return 0; }
extern "C" int __wrap_snd_seq_event_input(snd_seq_t *, snd_seq_event_t **out)
{
    if (!remaining)
        return terminal;
    *out = &event;
    return --remaining; // ALSA can return zero alongside a valid last event.
}
extern "C" int __wrap_snd_seq_drop_input(snd_seq_t *)
{
    ++drops;
    remaining = 0;
    return 0;
}

int main()
{
    augment::MidiInput input;
    struct Case { int queued, end; bool overflow; };
    for (const auto [queued, end, expected] : {
             Case{0, -EAGAIN, false}, Case{255, -EAGAIN, false},
             Case{256, -EAGAIN, false}, Case{257, -EAGAIN, true},
             Case{256, -ENOSPC, true}, Case{10, -ENOSPC, true}}) {
        remaining = queued;
        terminal = end;
        drops = 0;
        bool overflow = !expected;
        input.drain(&overflow);
        if (overflow != expected || remaining != 0 || drops != int(expected)) {
            std::cerr << "queued=" << queued << " terminal=" << end
                      << " overflow=" << overflow << " expected=" << expected
                      << " remaining=" << remaining << " drops=" << drops << '\n';
            return 1;
        }
    }
}
