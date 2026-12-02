# Shared perceptual color

perceptual-color.hpp is the byte-identical native SDR helper from
obs-plugin 9917973, matching Colorway bdb6445. qt-color.hpp adapts
QColor to normalized encoded RGB. Keep explicit provenance when
refreshing the mirror; no dependency on another running plugin.

Contrast repair in rotary-paint.h keeps the native passing pigment
and the existing polarity policy. Failing pigments move toward the
contrast pole in OKLab, fitting each candidate to SDR gamut before
8-bit contrast testing. Keep a passing endpoint (where the requested
ratio is attainable) even if the search is locally non-monotonic.
AudioBus uses shared luminance/contrast, retaining its existing
route-ink, outline and blending policies. Existing gradient patterns,
interpolation, animation and relief blending are unchanged.
This is GUI-side math, not a video pixel processing path.
