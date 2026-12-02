# Changelog

## Unreleased

### Optimizations

- Use 4,096-frame DSP audio rings and scale the device latency cap to the ring size. [Memory and package validation](docs/gearmulator-2.2.28.md#reprise-des-optimisations-cpu-et-ram)
- Distribute DSP and related workers across the fast cores allowed by the host and report DSP CPU for the active instance. [Scheduling validation scope](docs/gearmulator-2.2.28.md#reprise-des-optimisations-cpu-et-ram)
