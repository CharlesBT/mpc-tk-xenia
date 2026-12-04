# Changelog

## 1.1.1

### Fixes

- Supply audio to accelerated MPC Arranger bounces on demand when the host confirms offline processing or starts an accelerated render after reconfiguration. [Bounce validation](docs/gearmulator-2.2.28.md#follow-up-on-accelerated-arranger-renders)
- Restore the reference pick-list artwork and inverted selection in Classic and Shadow while reusing the shared tab backgrounds. [Skin comparison](docs/memory-benchmark.md#follow-up-candidate-with-reference-menus)
- Close the shared Xenia log when the last instance is removed. [Log lifetime checks](docs/cpu-benchmark.md#shared-log-lifetime)
- Reset local momentary controls after use and refresh bank and preset readbacks when RANDOM changes the sound. [CPU and control validation](docs/cpu-benchmark.md#follow-up-on-mpc-one-gen-2)
- Keep MIDI Bank Select pending until a valid Program Change, and follow the new sound in the patch and bank pages.
- Save valid JSON for edited sounds and preserve the restored bank when a project loads during a pending bank change.

### Optimizations

- Update the emulation engine to Gearmulator 2.2.28. [Port and validation](docs/gearmulator-2.2.28.md)
- Use 4,096-frame DSP audio rings and scale the device latency cap to the ring size. [Memory and package validation](docs/gearmulator-2.2.28.md#cpu-and-memory-optimization-follow-up)
- Distribute DSP and related workers across the fast cores allowed by the host and report DSP CPU for the active instance. [Scheduling validation scope](docs/gearmulator-2.2.28.md#cpu-and-memory-optimization-follow-up)
- Reduce contention between two synth instances on MPC One Gen 2 by moving the MCU that shares the first DSP core and adding 256 frames of live refill headroom. [CPU benchmark](docs/cpu-benchmark.md#move-only-the-mcu-sharing-the-first-dsp-core)
