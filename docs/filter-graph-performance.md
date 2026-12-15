# Filter Graph incremental update qualification (E-21)

## Reproduce

Use the isolated native OBS runner on Linux with an already built module:

```sh
tests/native/run-filter-graph.sh /path/to/aftermarket.so --benchmark
```

The fixture creates a real color source and ten native color-correction
filters, opens the Source Inspector graph, alternates the first filter's
gamma between 0.5 and 0.25, dispatches editingFinished, and drains the GUI
event queue twice. Five warm-up edits precede 20 measured edits. Each
sample verifies both the control and actual native setting. A guarded
pointer to the last filter's control records whether the neighbor survives.
The measured interval includes edit dispatch and event processing; it does
not measure end-to-end displayed frame latency, OBS rendering throughput,
or CPU utilization. p95 is the 19th ordered sample out of 20.

## Local qualification

One sequential run per binary, separate disposable OBS sessions, same
Linux X11 / software GL fixture and benchmark harness.

| Metric | Pre-E-21 preserved binary | Incremental implementation |
| --- | ---: | ---: |
| Measured edits | 20 | 20 |
| Median edit + event-drain time (ms) | 213.523 | 98.912 |
| p95 (ms) | 218.051 | 104.973 |
| Neighbor control retained | 0/20 | 20/20 |

Median interval 53.7% lower (2.16x speed ratio). This is a local comparative
measurement, not a general hardware-independent performance guarantee.

Baseline binary copied by the original pre-E-21 regression runner (local
evidence /tmp/am-filter-graph.4cTkqq); SHA-256
7ff28fcf2c72b4f754e46e5165a6cb462b321f6fca20cbf6b860c91afbdbab99.
Updated module SHA-256
89fb8a6984f9e31ee32e186f87df96c6b1bc19805c3c8362a7e98c872fdf26f3.
Logs /tmp/am-e21-bench-{baseline,current}.log. Both benchmark sessions
passed both setup/edit checks. Tests are Linux-specific; no Windows/macOS
or hardware-rendered latency claim.

Geometry identity is independently verified by markers on actual scene
items (not raw pointer addresses, which can be recycled). Dynamic form
reflow retains the downstream socket, its cable and the affected node's
drag grip while updating their positions. Unchanged filter cards survive
supported property and topology changes; inconsistent snapshots, explicit
full reloads, some metadata changes and layout/theme changes retain safe
reconstruction paths. Endpoint and external-source shelf widgets can
still be recreated during reflow.


## Current navigation and preview boundary

Both graph hosts retain the incremental update contract. Navigation uses
an independent canvas extent; the visible Output monitor is suspended
during panning, node/wire dragging and zooming, and resumes after 180 ms
of inactivity. In native Filters it borrows the existing OBS display;
Source Inspector uses optional bounded capture only while outputs are
idle. Neither pauses the source or Program feed. Native tests qualify
preview suspension and restoration on X11; these are functional checks,
not a repeat of the E-21 benchmark or a measured GPU saving.

See [current local qualification](ci.md)
and the [graph guide](user-guide.md#native-filter-graph) for the interaction contract.
