# Longpipe GPU admission dashboard qualification — 2026-12-04

Actual Aftermarket frontend and Sight build-tree module/sidecar tested together
in isolated OBS 32.2.0 profiles on Linux Mint, RTX 2070 SUPER, with software
OpenGL under Xvfb. Both matte and flow model sessions reported CUDA; ONNX
CPU partitions remain possible. No installed binary, scene or user settings
changed. Existing installed runtime dependencies were used via a test-specific
loader path. System plugins were not masked in these runs.

| Mode | Initial CUDA warps | Initial CPU warps | Initial reported denials | GUI checks |
| --- | ---: | ---: | ---: | --- |
| Normal, 256 MiB reserve | 1 | 0 | 0 | 6/6 |
| Forced denial, 1048576 MiB reserve | 0 | 1 | 1 | 6/6 |

Both runs validated real source creation, producer execution, dashboard action,
native dashboard, exact displayed producer counters, and a positive matching
delta after another actual image change. Both exited zero and OBS reported
zero memory leaks. No physical rendering performance or actual low-VRAM
stress claim; the forced reserve is a deterministic admission control.

Exact same staged binaries in both runs (SHA-256):

- `aftermarket/bin/64bit/aftermarket.so`: `a192cc149893504ab1f7cf9761a95b16a4e5debeaf39a5bdad66659f5ae95f0b`
- `live-latent-lab-sight/bin/64bit/live-latent-lab-sight.so`: `9673fc2af59a7d58697c39efb4815d92f496068f43b29109f0236a9418b5160f`
- `live-latent-lab-sight/bin/64bit/libsight-longpipe-cuda-warp.so`: `b6cb825de7739b1de28cb40c4a6416a3a533138b326b098da0edeacbed922852`

Aftermarket baseline 42f0e11 and Sight telemetry baseline 1cd3114; qualification
was against staged binaries, not concurrent unrelated edits. Evidence:
`/tmp/am-diagnostics-longpipe.hInMJE` (normal) and
`/tmp/am-diagnostics-longpipe.H7BTZD` (denied), each with obs.log and dashboard.png.

## Reproduce

Use the existing verified local models and runtime. All paths must be explicit.
For the development workspace:

```sh
s="$HOME/loam/live-latent-lab-sight"
m="$HOME/loam/.cache/sight-realtime-models"
export DIAG_SIGHT_MODULE="$s/build-verified/live-latent-lab-sight.so"
export DIAG_SIGHT_WARP="$s/build-verified/libsight-longpipe-cuda-warp.so"
export DIAG_SIGHT_DATA="$s/data"
export DIAG_SIGHT_RUNTIME="$HOME/.config/obs-studio/plugins/live-latent-lab-sight/bin/64bit"
export DIAG_IMAGE="$m/longpipe-tiers-20261126/xl-fixture.png"
export DIAG_MODEL="$m/longpipe-tiers-20261126/xl-landscape-fp16-io32.onnx"
export DIAG_FLOW="$m/flow-qualification-20261126/xl-flow-landscape.onnx"
export DIAG_MOVED="$m/flow-qualification-20261126/xl-moved.png"
tests/native/run-diagnostics-longpipe.sh build/aftermarket.so 0
tests/native/run-diagnostics-longpipe.sh build/aftermarket.so 1
```

The probe uses private profiles and copies the module and sidecar together.
It does not install, download or modify models. It uses the actual frontend
dashboard rather than a fake Qt table. A matching delta is checked against
independent source procedure reads; an unusually slow host or concurrent
worker updates may require rerunning the probe with controlled load.

## Actual lease recovery dashboard — 2026-12-05

The optional Sight producer procedure sight_longpipe_warp_admission_v1
adds three read-only lifetime counters. Aftermarket collects them in one
optional group, using the existing missing/negative field handling.
All three are unavailable on older or malformed producers, not zero.
Retry attempts count additional calls, recovered warps count successful
GPU warps after retry, busy fallbacks count completed CPU warps with final
lease-busy reason. This is historical evidence, not a latency estimate or
a signal to modify settings.

The new test initially failed because the metrics were not exposed in the
snapshot; the two focused consumer/dashboard CTests then passed. Actual
frontend tests in two separate private OBS profiles confirmed the rows
matched independent real Sight procedure reads, with the original warp
counter delta check intact.

| Mode | Initial GPU/CPU/denial | Retry/recovered/busy | GUI checks |
| --- | --- | --- | --- |
| Actual private lease collision, retry enabled | 1/0/0 | 1/1/0 | 7/7 |
| Forced advisory VRAM denial | 0/1/1 | 0/0/0 | 7/7 |

Both exited zero and OBS reported zero memory leaks. The first test uses
Sight's test-only lease-collision source, which induces actual libc flock
contention on a private fixture inode; it does not emulate a natural
long-running model load. The second forces a reserve above physical
VRAM, not actual exhaustion. No installation, default policy change,
real-desktop GL performance or general deadline claim.

With the earlier reproduction environment, new explicit modes:

```sh
export DIAG_LEASE_PROBE="$s/tests/warp-lease-contention-probe.cpp"
tests/native/run-diagnostics-longpipe.sh build/aftermarket.so retry
DIAG_CHECK_ADMISSION=1 tests/native/run-diagnostics-longpipe.sh build/aftermarket.so 1
```

Check GPU headroom first. Runner uses a fresh private lease directory
and isolated OBS profile; test library is never installed. Raw evidence
and native dashboard captures are preserved on Windows at
AI-Storage/benchmarks/sight-actual-lease-20261205/dashboard-{retry,1}.

Full configured Aftermarket suite also passed: 57/57 tests, 15.68 s,
under Xvfb with two CTest jobs. The exact dashboard fixture, compiled
consumer and documentation are preserved in the same checkpoint.
