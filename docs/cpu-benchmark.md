# Xenia CPU usage on MPC

The optimization targets the parameter synchronization worker. It keeps its 10 ms interval for the current program and host notifications. It scans parameters only when an action needs to be released, a value needs to be read back or the engine reports a revision. When a control gesture defers a readback, the worker signals that work remains. Text, the shared skin and display notifications keep their existing update rates.

## Release comparison

The baseline is `4b527f7` with the local DSP memory and skin changes already present at the start of testing. The candidate differs only in `src/XeniaPlugin.cpp`. Both binaries are ARM64 builds compiled with Zig for Cortex-A55, glibc 2.36 and MPC Plugin SDK 1.1 (`c2a720c`).

| ELF | SHA-256 |
|---|---|
| Baseline | `e739282bc23c78f2bdee9a514e957ff33bcce80e145767cfbe84a35fec2fd6a8` |
| Candidate | `436c5106d6dbfb2feda40ab8e2fec006d0715cbd2713cdb01648e275ae60b8c5` |

| Case | Local verification |
|---|---|
| BLD-02 | Passed with `tools/validate_sdk.py`. Zero errors and 508 existing Q-Link geometry warnings on the same skin. The generic SDK validator also flags the missing `file32` entry. Xenia declares ARM64 only. |
| PAR-02 / LIF-01, partial | Windows host with a simulated engine. Eight PRESET + repetitions on two instances without audio callbacks, followed by one repetition on the remaining instance after closing the other. |
| STA-02 / STA-03, partial | VST contract, synthetic legacy state restoration, MPCP save, rejection of a truncated chunk and state after closing another instance. |
| PERF-01 | Four simulated engine instances on Windows with callbacks stopped. After a 2 s warmup, two 10 s measurements per build in alternating order yielded 0.31 to 0.62% of one core for each version. |

## Comparison on MPC One Gen 2

The standalone VST harness used firmware 3.10.1.12 and the XT 2.33 ROM already on the MPC. It loaded the binaries from a temporary directory. The allowed core mask was 0–7. The frequency policies exposed a maximum of 1.8 GHz for cores 0–3 and 2.4 GHz for cores 4–7.

Measurement starts after a 2 s warmup with the DSP clock at 100%. CPU usage expresses the harness process's CPU time across all threads as a percentage of one core's capacity. The p99 and maximum measure a single instance's `processReplacing` call. With 128-frame blocks, the block period is 2.90 ms at 44.1 kHz and 2.67 ms at 48 kHz. Dropouts come from the engine counter read at the beginning and end of each window. Onset is measured from the MIDI event offset at the middle of the block to the first sample in either channel whose amplitude exceeds 0.0001.

| Workload | CPU baseline → candidate | P99 / max baseline → candidate | Dropouts |
|---|---:|---:|---:|
| 2 paused instances, 2 × 8 s per build | 1.805 / 1.796% → 1.452 / 1.440% | Callbacks stopped | 0 in both builds |
| 1 instance, callbacks without MIDI, 5 s at 44.1 kHz | 66.40% → 63.17% | 3.50 / 10.21 µs → 3.21 / 11.08 µs | 0 → 0 |
| 1 instance, held chord, 7 s at 44.1 kHz | 68.35% → 64.07% | 2.92 / 23.92 µs → 3.21 / 46.08 µs | 0 → 0 |
| 2 instances, held chord, 7 s at 48 kHz | 124.77% → 124.41% | 7.00 / 59.50 µs → 7.88 / 59.50 µs | 0 → 0 |
| 2 instances, preset changes, 20 s at 44.1 kHz | 127.36% → 128.47% | 3.50 / 35.58 µs → 3.50 / 44.33 µs | 0 → 0 |
| 2 instances, preset changes, 45 s at 44.1 kHz, reversed order | 125.26% → 127.37% | 4.08 / 45.21 µs → 3.79 / 36.17 µs | 0 → 0 |

While paused, the harness process uses 19.7% less CPU on average, a reduction of 0.35 percentage points of one core's capacity. Silent playback and each held-chord workload were measured once per build. For the held chord, stereo RMS changes from 0.1441 to 0.1458 at 44.1 kHz and from 0.1384 to 0.1392 at 48 kHz. First onset changes from 30.07 to 30.16 ms at 44.1 kHz and from 31.60 to 32.54 ms at 48 kHz. Two instances reached readiness in 0.75 to 0.87 s on the baseline and 0.79 to 0.89 s on the candidate.

The two preset-change runs show an increase of 1.11 to 2.11 percentage points in total CPU usage. In the 45 s run, RMS changes from 0.0867 to 0.0879. The number of samples above full scale drops from 77 to 4. All samples were finite and all calls completed within the block period. The measurements show lower CPU usage while paused. Attributing the difference under load would require per-thread measurements and more repetitions.

Both builds still have detailed engine startup tracing enabled. Time to readiness includes that tracing. The `mpc-short.log`, `mpc-live.log` and `mpc-soak.log` captures and the harness are in `build/cpu-optimization/`.

The PERF-01 and PERF-02 measurements above cover the standalone harness. The application validation is recorded in the follow-up below.

## Follow-up on MPC One Gen 2

Test date 2026-12-03. MPC OS 3.10.1.12 with XT ROM 2.33.

The original parameter-worker A/B uses the same historical binaries listed above. A second pair compares Gearmulator 2.2.28 with the 4,096-frame DSP rings alone against the same engine and rings with the worker placement change in `f8f6b25`. See the [migration report](gearmulator-2.2.28.md#cpu-and-memory-optimization-follow-up) for those binary hashes.

Code review found that local momentary controls set the per-parameter release flag without marking the worker's pending scan. RANDOM could also leave a bank or preset readback pending. Both paths now signal the worker. The Windows VST test with a simulated engine reproduced the local release failure on `c4eeef6` and passed with the fix, including repeated PRESET +, RANDOM and + FAV calls across two paused instances and another call after one instance was closed.

The ROM-based host suite now waits for the worker's RANDOM release notification before sending audio or forcing a test tick. Its test source compiled locally. The focused Windows regression ran with the simulated engine.

The isolated app build is **Xenia CPU Beta**, VST UID `XenC`, with SHA-256 `aa2049f79d798e0d34c860834e32f6e10a891df4b293af860428fbed20b754fc`. It includes the local momentary fix on top of `c4eeef6` and uses the existing optimized skin, SHA-256 `7a5c08fce7df19e9c3b1ae85129e7024a74821827342654d012fe5e43112ef0d`. BLD-02 passed with zero validation errors and the 508 known Q-Link geometry warnings.

The standalone harness sampled Linux thread CPU clocks at the measurement boundaries. Threads were grouped by name and allowed core mask. The historical two-instance preset runs used 44.1 kHz, 128 frames, 2 s of warmup and 10 s of measurement in ABBA order. Combined interface worker CPU went from 1.66–1.71% to 1.29–1.31% of one core. Process CPU varied from 122.63–142.90% on the baseline and 112.88–123.55% on the candidate as DSP, MC68331 and producer loads varied. The baseline recorded 0 and 169 new dropouts, and the candidate recorded 333 and 830. Lower worker CPU is reproducible in these runs. The audio throughput differed and a total CPU gain under preset load is unverified.

| Gearmulator 2.2.28 with smaller rings, before → after worker placement | Process CPU | DSP CPU, thread clocks | Maximum callback |
|---|---:|---:|---:|
| 2 held instances, 48 kHz, 2 × 8 s per build | 122.61–123.58% → 121.15–122.44% | 57.39–58.63% → 54.13–54.79% | 58.92 µs → 145.54 µs |
| 2 instances changing presets, 44.1 kHz, 2 × 10 s per build | 124.01–124.90% → 121.45–123.66% | 58.22–58.31% → 53.84–55.36% | 32.67 µs → 143.50 µs |
| 4 paused instances, 48 kHz, 1 × 5 s per build | 2.91% → 1.19% | 0% → 0% | Callbacks stopped |

Both current builds produced zero new dropouts and zero late callbacks. The placement candidate distributed the two DSPs across cores 4 and 5, while the reference used core 4 for both. The worst callback increased to 146 µs and remained within the 2.67 ms period at 48 kHz. With two instances, PSS stayed near 119 MiB for both compact-ring builds. With four paused instances, it was 233.0 MiB before placement and 232.2 MiB after. Locked pages returned to zero after closing all instances. The ARM64 DSP-memory and device probes passed. Raw timings, onset, levels and per-thread data are in `build/cpu-optimization/follow-up-mpc.log`.

| MPC application case | Result |
|---|---|
| BLD-02 / UI-02 | Pass for loading and displaying the PLAY page. The application mapped the installed `Xenia CPU Beta/VST/xenia-arm64.so` and the installed module and skin matched the package hashes. |
| PAR-02 | Pass for the touch controls tested. Two RANDOM presses changed the first instance from A001 CS-80 to B087 Space Night and then B034 WarmPad, with bank, preset name and controls following. The highlighted PLAY Q-Link group displayed its four assignments. A touch drag changed Filter 1 Cutoff from 87 through 0 to 37. Physical Q-Link knob movement was not exercised. |
| STA-04 | Pass for a two-instance project. After saving, closing and reopening the test copy, the first instance showed B034 WarmPad with cutoff 37 and the second showed A001 CS-80 with cutoff 57. Both states were also present in the saved project. |
| AUD-01 | Pass for playback after reopening. The stereo track mixer showed signal on both Xenia tracks, with peak readings of -30.01 and -6.87 dB. |
| LIF-01 | The standalone unload passed. New Project restarted ACVS both with the test project and with a blank project that had no beta module mapped. The [in-project removal check](#removing-instances-during-playback) isolates track removal from that project switch. |

Application captures are in `build/cpu-optimization/`, including `beta-random1.png`, `beta-random2.png`, `beta-reopened.png`, `beta-reopened-second.png` and `beta-live-meters.png`.

### Removing instances during playback

On the MPC One Gen 2 with MPC OS 3.10.1.12, the test used Xenia CPU Beta `XenC`, module SHA-256 `aa2049f79d798e0d34c860834e32f6e10a891df4b293af860428fbed20b754fc`. With the skin closed, the four-bar sequence looped while the two plugin tracks were deleted through Track Settings. No transport relaunch or project switch occurred between the two removals. [Akai Track Settings](https://support.akaipro.com/en/support/solutions/articles/69000868179-mpc-3-standalone-sending-a-program-change-message-on-play)

| Running project | ACVS PID / start ticks | DSP A / MC68331 threads | Beta module mappings | Process PSS |
|---|---|---:|---:|---:|
| Before removing the first instance | 23708 / 4374317 | 2 / 2 | 7 | 511,101 KiB |
| After removing Plugin 001 | 23708 / 4374317 | 1 / 1 | 7 | 471,037 KiB |
| After removing Plugin 001-1 | 23708 / 4374317 | 0 / 0 | 0 | 425,989 KiB |

Playback continuity passed. The surviving track produced stereo output in the mixer with a peak reading of −7.27 dB. The same DSP and MC68331 thread IDs remained until that track was removed. ACVS kept the same PID and start time, and all beta mappings disappeared. The `/tmp/xenia.log` descriptor remained open in both the first zero-instance snapshot and the idle check 48 s later. The saved project retained its original SHA-256. Local evidence includes `lif-survivor-meter.png`, `lif-zero-playing.png`, `lif-idle-after-removal.png` and the `instance-*.log` snapshots under `build/cpu-optimization/`.

### Physical Q-Link check

On December 4, the MPC One Gen 2 running MPC OS 3.10.1.12 loaded the same `XenC` module, SHA-256 `aa2049f79d798e0d34c860834e32f6e10a891df4b293af860428fbed20b754fc`. On the saved two-instance test project, the first track's PLAY page showed WarmPad and values 37, 8, 74 and 55 for Filter 1 Cutoff, Filter 1 Resonance, Filter 1 Envelope Amount and Amp Envelope Release. The package maps Screen Q-Links 13–16 to `play_v1`–`play_v4`. The MPC pull-down showed Screen mode and Q-Link 13. [Akai Q-Link controls](https://support.akaipro.com/en/support/solutions/articles/69000880590-mpc-one-g2-troubleshooting-guide)

PAR-02 remains incomplete for physical encoders. After the operator reported turning the top encoder, all four readbacks still matched their starting values. The test did not capture the hardware event or establish why the value stayed at 37. The PLAY group was then explicitly selected for a repeat. Evidence is in `qlink-track-a-before.png`, `qlink-a-1.png` and `qlink-mode.png` under `build/cpu-optimization/`.

The repeat confirmed no visible change after the operator turned the top and second encoders on PLAY. Cutoff and Resonance remained 37 and 8. On FILTER the direct Q-Link 13 assignment is `F1Cutoff` at index 49. The operator confirmed seeing FILTER and turning the top encoder. The cutoff again remained 37. The installed Q-Link file matched the package SHA-256 `b920f7a2c56d11cecd0586433fc733e0675be9ec02c03c454582df2d51418162`. Captures are `qlink-confirmed-cutoff.png`, `qlink-confirmed-resonance.png` and `qlink-filter-confirmed.png`. These results show a failed response on the tested encoders. They leave the source of the failure open.

The MPC system drawer changed its current control from Q-Link 13 to Q-Link 14 when the operator used the second physical knob. This confirms control selection reached the system UI. It does not show whether a rotation delta reached the plugin parameter callback. PAR-02 failed for changes via the two tested encoders. Encoders 3 and 4 and routing on the second instance were not verified. See `qlink-input-before.png` and `qlink-input-after.png`.

A diagnostic `XenC` build (`f48a73dc091b6ec26c8e37ed170a94137b6731ba7eb81e57da81c743b94c8c5c`) logged 420 VST parameter changes from the four encoders in order. The indices were 75, 76, 79 and 139, which resolve to `ArpClock`, `ArpRange`, `ArpNoteOrder` and `Lfo2Symmetry` in Xenia. Touching the PLAY cutoff moved it from 37 to 52. Both test tracks retained the four Vavra assignments in `program.customisable.mapping`, copied when the original test project was derived from a Vavra fixture. The installed Xenia `Q-Links.json` already assigned those positions to 246, 248, 250 and 252. A separate copy named `0 Xenia QLinks.xpj` clears the stored screen mappings on both tracks so the MPC can load the Xenia assignments. The original fixture was preserved. The failing trace is in `build/cpu-optimization/qlink-trace-clockwise-full.log`.

PAR-02 passed for all four physical encoders on PLAY on both tracks in the corrected fixture. The four clockwise turns produced callbacks only at indices 246, 248, 250 and 252 and only on the active instance. Plugin 001 recorded 66 callbacks and displayed 37, 8, 74, 55 before and 51, 24, 90, 75 after. Plugin 001-1 recorded 98 callbacks and displayed 57, 0, 98, 48 before and 76, 27, 127, 68 after. The isolated beta was restored to the non-instrumented build after the encoder check. See `qlink-trace-copy-{a,b}.log` and `qlink-copy-{a,b}-{before,after}.png` under `build/cpu-optimization/`.

### Shared log lifetime

The original beta left `/tmp/xenia.log` open after the last instance was removed and the module disappeared from ACVS. Each engine instance now holds a lease on the shared log. The first instance opens it and the last closes it after its worker has joined. A mutex serializes writes and the open and close transitions.

The ARM64 Release module with the fix, built from the working tree, has SHA-256 `dddb8e12bad5daeaf5d8c977368095cf5ad8d1662bb5abd79feedc8bbe55d7c9`. On the MPC One Gen 2, OS 3.10.1.12, the standalone ARM64 engine test passed three two-instance cycles with alternating removal order and no ROM. Each cycle measured 0 → 1 → 1 → 0 log descriptors via `/proc/self/fd`. The test executable SHA-256 is `27e4e872989045abaec5f08de866f171c4129a40784730740044fe3cd7f9c75e`. The standalone transcript is in `build/cpu-optimization/log-lifetime-mpc.log`.

The non-instrumented Xenia CPU Beta `XenC`, SHA-256 `adfbd80be850945b7dbd0d0a77b97ea1b3ee3a4882d6140a019ec8cba07b107e`, passed the two-instance removal test in the MPC application on December 4. The four-bar sequence looped during both removals. ACVS retained PID 2042 and start ticks 272654. The surviving track produced stereo output in the mixer with a peak reading of −6.66 dB.

| Checkpoint | `/tmp/xenia.log` descriptors | DSP A / MC68331 threads | Beta module mappings |
|---|---:|---:|---:|
| Both instances loaded | 1 | 2 / 2 | 7 |
| Plugin 001 removed | 1 | 1 / 1 | 7 |
| Plugin 001-1 removed | 0 | 0 / 0 | 0 |
| Playback stopped, 20 s after the zero-instance snapshot | 0 | 0 / 0 | 0 |

The saved project retained SHA-256 `83cde7c600ecc451f1cc6a6dca14fc91d391f08bffa868efe906ba1938d53303`. See `instance-log-{two,one,zero,idle}.log` and `log-app-{survivor,zero,idle}.png` under `build/cpu-optimization/`.

### December 4 extended standalone runs

The Release module from `cabbbcf` (SHA-256 `ad315d8276af54a2d16e29597820dcac81fe51c722d4ba4ece7bfe7562ae0e48`) ran on the One Gen 2, firmware 3.10.1.12 with XT ROM 2.33. Each 60-second run used two instances, 128-frame callbacks and a two-second warm-up. CPU is expressed as a percentage of one core. Callback time measures one `processReplacing` call.

| Workload | CPU | Callback p99 / maximum | New dropouts | RMS |
|---|---:|---:|---:|---:|
| Held, 48 kHz, CPU Beta project open | 122.01% | 26.83 / 114.92 µs | 2,238 | 0.19454 |
| Preset changes, 44.1 kHz, CPU Beta project open | 123.86% | 7.00 / 51.63 µs | 2,326 | 0.08071 |
| Held, 48 kHz, app idle at project selection | 121.34% | 8.46 / 224.88 µs | 0 | 0.19897 |

All callback maxima remained within the block periods and the DSP threads occupied cores 4 and 5. The two runs with the CPU Beta project open failed the audio continuity criterion. The single idle run passed that criterion with the same Release module and an equivalent harness build with optional post-unload sampling disabled. Repeat each condition and isolate the application workload before attributing the difference. The short December 3 affinity A/B and these longer runs cover distinct binary revisions and workloads. Full output is in `build/perf-2.2.28/dec04-final.log` and `build/perf-2.2.28/dec04-post.log`.
