# Audio pressure and DAC44 fault dashboard qualification — 2026-12-04

Optional, read-only producer contracts: Sight `sight_longpipe_audio_pressure_v1`
(lifetime skips); Sound `sound_dac44_pipeline_faults_v1` (four independent
lifetime counters) and `sound_dac44_transport_failure_v1` (retained last
failure). Only known source IDs and types are queried. Missing or malformed
values are unavailable; historical error text is not a current error state.
The dashboard shows the full status in tooltips and the copied report.

The Qt/libobs fixture failed on missing new rows before implementation,
then passed with valid, legacy, malformed, empty-history, and recovered
source cases. Full Aftermarket CTest: 57/57 passed (31.53 s),
`/tmp/am-pressure-ctest.log`. The actual OBS 32.2 frontend test loads the compiled
Aftermarket, Sight and Sound modules and real CUDA Longpipe XL and
DAC44 models in a temporary profile. The probe confirms the native
codec child exited before sending live audio; the actual producer reports
peer closure in the request header. The dashboard shows the history and
matches all four real counter values. A separate deterministic held
pressure lease produces actual Sight cadence skips, positive refresh
deltas and normal cadence recovery after release.

Both GUI executions reported all 13 assertions true, OBS exit 0 and zero
reported memory leaks. The initial runner returned failure because it
expected 12 rather than 13 checks; the corrected runner passed.
Final evidence: `/tmp/am-diagnostics-pressure.s5uQaK/obs.log` and
`/tmp/am-diagnostics-pressure.s5uQaK/dashboard.png`.
First evidence: `/tmp/am-diagnostics-pressure.JQaRFk/obs.log`.
Qt/libobs build/test logs: `/tmp/am-dac44-diag-{red-build,build}.log`.
This is actual same-process producer/consumer GUI qualification with
a deterministic pressure fixture, not simultaneous sustained wet audio
under naturally triggered pressure. The separate Sound benchmark
previously qualified natural pressure publication and response. Software
OpenGL under Xvfb, actual CUDA model sessions; not physical rendering
performance qualification. No production installation or push.

## Reproduce

Use existing prepared local model/runtime paths; no downloads required.
From Aftermarket's repository:

```sh
s="$HOME/loam/live-latent-lab-sight"
q="$HOME/loam/live-latent-lab-sound-public"
r="$HOME/loam/.cache/dac44-onnx-c831ed0"
m="$HOME/loam/.cache/sight-realtime-models"
export DIAG_SIGHT_MODULE="$s/build-verified/live-latent-lab-sight.so"
export DIAG_SIGHT_DATA="$s/data"
export DIAG_SIGHT_WARP="$s/build-verified/libsight-longpipe-cuda-warp.so"
export DIAG_SIGHT_RUNTIME="$HOME/.config/obs-studio/plugins/live-latent-lab-sight/bin/64bit"
export DIAG_SOUND_MODULE="$r/obs-build/live-latent-lab-sound.so"
export DIAG_SOUND_DATA="$q/data"
export DIAG_DAC_HELPER="$r/obs-build/sound-dac44-native"
export DIAG_DAC_MODELS="$r"
export DIAG_IMAGE="$m/longpipe-tiers-20261126/xl-fixture.png"
export DIAG_MODEL="$m/longpipe-tiers-20261126/xl-landscape-fp16-io32.onnx"
export DIAG_FLOW="$m/flow-qualification-20261126/xl-flow-landscape.onnx"
tests/native/run-diagnostics-audio-pressure.sh build/aftermarket.so
```

The fixture requires Linux pidfd support and an OBS 48 kHz stereo audio
configuration. It only terminates its own created codec child. The runner
stages binaries in a new temporary OBS home, leaving the live profile
unchanged. Installed system modules can still load unless the existing
optional system-plugin directory mask is supplied.
