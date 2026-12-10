# FPS-R Changelog

All notable changes to this project will be documented in this file.
The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).


## Unreleased

None

---
## [3.0.25] - 2026-12-10
commit-id: f8143f57c204bbef9890c63fc77f090416b155f2

> [!WARNING]
> **BREAKING CHANGE — Architectural Harmonization, Multi-Stream Expansion & Enum-Driven Phrasing**:
> - **Unified Temporal Nomenclature & Casing**: All base function signatures (`fpsr_sm_base`, `fpsr_tm_base`, `fpsr_qs_base`, `fpsr_bd_base`) and caller routines have been refactored from legacy snake_case (`min_hold`, `block_size`, `streams_number`) to standard camelCase (`holdMin`, `blockSize`, `streamsNumber`). Switched/sampling interval terminology across all engines has been unified under `macroPeriod` and `macroPeriodOffset` (`periodSwitch` in TM, `streamSwitchDur` in QS, `reseedInterval` in SM).
> - **Quantised Switching (QS) N-Stream Generative Expansion**: `fpsr_qs_base` has been upgraded from a hard-coded dual-stream oscillator to an arbitrary $N$-stream compositing engine with custom wavetable injection (`FPSR_Wavetable`), structured inter-stream operators (`FPSR_QsInterOp`: Switch, Average, Min, Max, Multiply, Difference), and multi-wave stack phrasing modes (`FPSR_QsWaveMode`: Single, Pair, Stack, Stochastic).
> - **Bitwise Decode (BD) Time-Division Switching & Typed Enums**: Replaced string comparisons with structured C enums (`FPSR_BdIntraOp`, `FPSR_BdInterOp`) and added single-stream Time-Division Multiplexing (`FPSR_BD_INTER_SWITCH` via `macroPeriod` and `macroPeriodOffset`), enabling $O(1)$ fast-path rhythmic stream switching alongside XOR/OR/AND compositing.

### Added
- **Bitwise Decode (BD) Structural Enums (`resources/code/c_reference/fpsr_algo_base_reference.c`)**:
  - `FPSR_BdIntraOp`: Static modes (`NONE`, `NOT`, `LSHIFT`, `RSHIFT`, `ROTL`, `ROTR`) and controller-paired dynamic modes (`LSHIFT_DYNAMIC`, `RSHIFT_DYNAMIC`, `ROTL_DYNAMIC`, `ROTR_DYNAMIC`).
  - `FPSR_BdInterOp`: Added `FPSR_BD_INTER_SWITCH` (0) for single-stream phrasing alongside boolean multi-stream compositors (`XOR`, `OR`, `AND`).
- **Bitwise Decode (BD) Time-Division Switching**:
  - Added single-stream phrasing path (`interOp == FPSR_BD_INTER_SWITCH`), routing generation to only the active stream selected by `macroPeriod` and `macroPeriodOffset` to drastically reduce memory and execution overhead.
- **Quantised Switching (QS) Multi-Stream Architecture**:
  - Introduced `FPSR_QsInterOp` and `FPSR_QsWaveMode` enums for multi-stream synthesis.
  - Added extensible custom wavetable support (`FPSR_Wavetable`).

### Changed
- **Parameter Harmonization across Base Reference Implementations**:
  - **Stacked Modulo (SM)**: Standardized to `macroPeriod`, `macroPeriodOffset`, `holdMin`, `holdMax`, `holdOffset`, `valueSeedOffset`.
  - **Toggled Modulo (TM)**: Standardized to `macroPeriod`, `macroPeriodOffset`, `periodA`, `periodB`, `periodAOffset`, `periodBOffset`, `valueSeedOffset`.
  - **Bitwise Decode (BD)**: Standardized parameters to camelCase (`blockSize`, `streamsNumber`, `streamsOffset`, `intraOp`, `dynamicShiftBits`, `staticShiftAmount`, `interOp`, `macroPeriod`, `macroPeriodOffset`, `valueSeedOffset`). Retained `blockSize` to distinguish discrete macro-block framing from cyclic wave periods.
  - **Quantised Switching (QS)**: Aligned switch clocks to `macroPeriod` / `macroPeriodOffset` and standardized frequency/quantization boundaries.

## [3.0.24] - 2026-12-09
commit-id: 7a824673f956a04d4fcc146cbc0bd905f1718301

> [!WARNING]
> **BREAKING CHANGE — JavaScript Runtime & Web UI Parameter Harmonization with Canonical C Reference**:
> - **Parameter & Key Renaming (SM, TM, QS, BD)**: The JavaScript core runtime (`fpsr_core_lib.js`), interactive visualizer (`fpsr_visualiser.html`), and fitting utility (`fpsr_fit.html`) have been brought into strict parity with the canonical C wrapper reference (`fpsr_algo_wrap_reference.c`). Object destructuring and parameter keys have been renamed from legacy conventions (`minHold`, `maxHold`, `reseedInterval`, `seedInner`, `seedOuter`) to standard rhythmic and plateau terminology (`holdMin`, `holdMax`, `period`, `periodOffset`, `holdOffset`, `periodSwitchOffset`, `periodAOffset`, `periodBOffset`).
> - **TM Decoupled Dual Phase Offsets**: Toggled Modulo (TM) parameters and UI controls split the legacy shared outer offset into independent channels (`periodAOffset`, `periodBOffset`), altering TM configuration dictionaries and sequence evaluation.
> - **Universal `valueSeedOffset` Integration**: Formally added `valueSeedOffset` across SM, TM, and QS parameter dictionaries, UI sliders/inputs, and detail dispatchers, matching BD and the C reference.
> - **Serialization & Capsule Schema Update**: Config capsules, session ledgers, and preset loaders now serialize and ingest canonical parameter names (retaining backward-compatible fallbacks for legacy capsules).

### Changed
- **Modular JavaScript Runtime Library (`resources/code/html_javascript/fpsr_core_lib.js`)**:
  - Aligned parameter destructuring in `fpsr_sm_base_js`, `fpsr_tm_base_js`, `fpsr_qs_base_js`, and `fpsr_bd_base_js` to canonical C names and defaults while maintaining backward-compatible fallbacks for legacy keys.
  - Updated HPQ continuum telescopic extensions (`fpsr_sm_get_details`, `fpsr_tm_get_details`, `fpsr_qs_get_details`, `fpsr_bd_get_details`) to override canonical phase offsets (`periodOffset`, `periodSwitchOffset`, `quantOffset1`/`quantOffset2`, `valueSeedOffset`) instead of legacy inner/outer seed names.
- **Interactive Visualizer (`resources/code/html_javascript/fpsr_visualiser.html`)**:
  - Aligned all control panel labels, slider/input IDs, and tooltips across SM, TM, QS, and BD panels with canonical C naming conventions.
  - Updated `updateParams()` to ingest canonical keys and types (`BigInt`/`Number`) directly into `globalParams`.
  - Refactored random seed generation and defaults reset handlers to target new element IDs (`sm_periodOffset`, `sm_holdOffset`, `tm_periodSwitchOffset`, `tm_periodAOffset`, `tm_periodBOffset`, etc.).
  - Updated `getSerializedEngineParams` and `applyCapsuleToUI` to export and deserialize canonical parameter keys while providing backward-compatible fallbacks for legacy capsule payloads.
- **Fit Explorer (`resources/code/html_javascript/fpsr_fit.html`)**:
  - Synchronized SM, TM, QS, and BD HTML control panels, input IDs, and labels with the visualizer and C reference.
  - Updated `readParams()` to build parameter objects adhering to canonical C taxonomy.
  - Aligned random seed generator (`newSeedsButton`), sample generator (`sampleBtn`), and input event listener registry (`PANEL_INPUTS`) to canonical parameter IDs.

## [3.0.23] - 2026-12-09
commit-id: 6049302ec0ae5822b614292e1c360d4fa3e38c71

> [!WARNING]
> **BREAKING CHANGE — Jupyter Notebook Analysis Suite Parity, Signature Alignment, and Output Vector Realignment**:
> - **Signature & Parameter Harmonization (SM, TM, QS, BD)**: The analytical notebook (`fpsr_algoAnalysis.ipynb`) has been fully synchronized with canonical reference conventions (`fpsr_algorithms_wrap.py` and C reference implementations). Base and wrapper function parameter names and positional orderings now follow standard rhythmic/plateau terminology (`holdMin`, `holdMax`, `period`, `periodOffset`, `holdOffset`, `periodSwitchOffset`, `periodAOffset`, `periodBOffset`, etc.), breaking any notebook scripts or user cells relying on legacy positional or keyword arguments.
> - **Signature Expansion (`valueSeedOffset`)**: `valueSeedOffset` is now formally added across `_base` and `_get_details` signatures for SM, TM, and QS, shifting trailing argument positions (`finalRandSwitch`).
> - **QS Numeric Output Divergence**: Quantised Switching (`fpsr_qs_base`) aligns its final unipolar hash multiplier from `1000000.0` (1e6) to `1000000000.0` (1e9) and adopts the static 1024-point pre-baked unipolar wavetable (`FPSR_SINE_LUT_1024`), breaking output sequence parity with older notebook outputs while restoring bit-exact cross-platform determinism with canonical C and Python wrappers.
> - **TM Decoupled Phase Channels**: Toggled Modulo (`fpsr_tm_base` and `fpsr_tm_get_details`) splits the shared outer phase offset into independent `periodAOffset` and `periodBOffset` channels, modifying TM's invocation signature and sequence generation.
> - **BD Default Parameter Parity**: Aligned `fpsr_bd_get_details` parameter default signatures (`lod = 2`, `max_search_frames = 50`, `seg_block_length = 5`, `varispeed_hold_block_count = -1`) and calibrated `seq_bd` search limits from `100` to `50` frames.

### Changed
- **Jupyter Notebook Algorithmic Parity (`resources/code/data_analysis/fpsr_algoAnalysis.ipynb`)**:
  - **Stacked Modulo (SM)**:
    - Updated `fpsr_sm_base` and `fpsr_sm_get_details` signatures and internal routing to canonical parameter names (`holdMin`, `holdMax`, `period`, `periodOffset`, `holdOffset`, `valueSeedOffset`, `finalRandSwitch`).
    - Propagated `valueSeedOffset` through recursive LOD change-point probes and HPQ gap seed infill.
    - Updated sequence generator `seq_sm()` and analysis run cells to reflect updated call sites.
  - **Toggled Modulo (TM)**:
    - Replaced shared outer offset with decoupled dual plateau offsets (`periodAOffset`, `periodBOffset`) and integrated `valueSeedOffset` in `fpsr_tm_base` and `fpsr_tm_get_details`.
    - Updated sequence generator `seq_tm()` and comparative analysis plots.
  - **Quantised Switching (QS)**:
    - Embedded static unipolar sine wavetable (`FPSR_SINE_LUT_1024`) and lookup helper (`fpsr_sample_wavetable`), replacing dynamic trigonometric calls.
    - Upgraded hashing scale factor to `1e9` for bit-level IEEE-754 precision parity.
    - Added `valueSeedOffset` parameter to `fpsr_qs_base` and `fpsr_qs_get_details`.
    - Implemented lazy stream evaluation to compute only the selected stream per frame.
    - Updated `seq_qs()` sequence generation wrapper.
  - **Bitwise Decode (BD)**:
    - Restored return type annotations and aligned default parameters for `lod` and `max_search_frames` in `fpsr_bd_get_details` to match `fpsr_algorithms_wrap.py`.
    - Standardized `max_search_frames` in `seq_bd()` to 50 for consistent search boundary evaluation across all four engines.

## [3.0.22] - 2026-12-08
commit-id: 9f267d4ceee49962d2e442c22666ca433f938eb8

> [!WARNING]
> **BREAKING CHANGE — Python Parameter Harmonization & Output Sequence Discontinuity for SM, TM, and QS**:
> - **Argument Renaming (Keyword Calls)**: Base and wrapper function parameter names across **SM**, **TM**, and **QS** in `fpsr_algorithms.py` and `fpsr_algorithms_wrap.py` have been brought into strict alignment with canonical C reference conventions (`holdMin`, `holdMax`, `period`, `periodOffset`, `holdOffset`, `periodSwitchOffset`, `periodAOffset`, `periodBOffset`, etc.), breaking any Python call sites passing legacy keyword arguments (`minHold`, `maxHold`, `reseedInterval`, `seedInner`, `seedOuter`).
> - **Signature Expansion (`valueSeedOffset`)**: `valueSeedOffset` is now formally added to `fpsr_qs_base`, `fpsr_sm_get_details`, `fpsr_tm_get_details`, and `fpsr_qs_get_details` ahead of `finalRandSwitch`, shifting positional argument order.
> - **QS Numeric Output Divergence**: Aligned the final integer hash multiplier in `fpsr_qs_base` from `1000000.0` to `1000000000.0` (1e9) to restore IEEE-754 precision parity with the C reference, altering pseudo-random output sequences generated by QS.

### Changed
- **Python Reference Parity Alignment with Canonical C (`fpsr_algorithms.py` & `fpsr_algorithms_wrap.py`)**:
  - **Quantised Switching (`fpsr_qs_base`)**:
    - Aligned the final unipolar hash integer scaling multiplier from `1000000.0` (1e6) to `1000000000.0` (1e9), restoring bit-for-bit precision and deterministic parity with `fpsr_algo_base_reference.c`.
    - Integrated `valueSeedOffset` into `fpsr_qs_base` (preserving Pythonic paired-list signatures `quantLevelsMinMax`, `streamsOffset`, and `quantOffsets`), allowing output stream decorrelation without shifting phase or quantisation intervals.
    - Added complete type annotations across the `fpsr_qs_base` function definition.
  - **Wrapper Implementations & Detail Dispatchers (`fpsr_algorithms_wrap.py`)**:
    - Synchronized all embedded base algorithms (`fpsr_sm_base`, `fpsr_tm_base`, `fpsr_qs_base`) to canonical C reference signatures and logic.
    - Updated `fpsr_sm_get_details`, `fpsr_tm_get_details`, and `fpsr_qs_get_details` to accept and pass `valueSeedOffset` and decoupled phase channels through to base generators and recursive LOD search probes.
    - Updated `__main__` demonstration loops across all four algorithms (SM, TM, QS, BD) to use standardized parameter naming and invocations.

### Fixed
- **Toggled Modulo Scope & Phase Routing (`fpsr_algorithms_wrap.py`)**:
  - Resolved a `NameError` in `fpsr_tm_base` caused by residual references to legacy parameter names (`seedInner`, `seedOuter`).
  - Corrected internal routing to use `periodSwitchOffset`, decoupled dual plateau offsets (`periodAOffset` and `periodBOffset`), and `valueSeedOffset`.
- **Quantised Switching Output Struct Initialization (`fpsr_algorithms_wrap.py`)**:
  - Fixed an uninitialized `output` struct instantiation in `fpsr_qs_base` when populating `selected_stream_idx` and `randStreams`.

## [3.0.21] - 2026-11-24
commit-id: 500ae0fa619d4c59d5bd3da99d45c3acdc130e5b
### Changed
- **Lazy Stream Evaluation in Quantised Switching (`fpsr_qs_base`)**:
  - Re-routed stream evaluation into conditional branches so that only the active stream (`Stream 1` or `Stream 2` selected by `is_stream1`) computes its dynamic quantization levels, wavetable lookups, and quantised values.
  - Skips redundant PRNG draws and trigonometric lookups for the discarded stream, reducing per-frame computational overhead while maintaining 100% bit-exact deterministic parity.
- **HPQ Continuum Mode Routing Optimization (`_get_details`)**:
  - Streamlined Hierarchical Phrased Quantisation (HPQ) detail functions to branch directly between Mode 1 (Tape Varispeed anchor persistence) and Mode 2 (Telescopic Extension generative blocks) using `segment_index` and `varispeed_hold_block_count`.
  - Bypasses unnecessary gap seed hashing, struct allocation, and parameter cloning when evaluating within the initial anchor block runway.
- **Synchronized Implementations**:
  - Applied uniformly across all core runtimes and documentation:
    - C Reference: `resources/code/C_reference/fpsr_algo_base_reference.c`, `resources/code/C_reference/fpsr_algo_wrap_reference.c`
    - Python Reference: `resources/code/python/fpsr_algorithms.py`, `resources/code/python/fpsr_algorithms_wrap.py`
    - JavaScript Engine: `resources/code/html_javascript/fpsr_core_lib.js`
    - Data Analysis: `resources/code/data_analysis/fpsr_algoAnalysis.ipynb`

## [3.0.20] - 2026-11-19
commit-id: 71c19467506b48e9b05034156f2038e0f068229a

### Added
- **Fit Explorer (`resources/code/html_javascript/fpsr_fit.html`)**:
  - "Use current FPS-R curve" capture mode — captures the FPS-R curve over the whole extent (End Frame) as the user data, so a generated signal can be matched by another engine: generate a QS signal, capture it, then try to match it with TM or other settings, with no empirical dataset needed. Start Frame moves to the first captured FPS-R frame and the view (scroll position and zoom) is kept, so the live curve still matches the captured data exactly (combined loss 0) until the engine or a parameter changes, and the captured signal can still be scrolled and zoomed through afterwards. The summary records the source engine and the FPS-R frame range. Capturing only the viewport was rejected — it would throw away the rest of the signal and leave nothing to scroll to.
  - User data panel regrouped into "Generate" and "Upload" sub-frames — Generate holds the capture button and "Use sample data" in one row; Upload holds the file picker, drag-and-drop zone, and paste box.
### Changed
- **Fit Explorer (`resources/code/html_javascript/fpsr_fit.html`)**:
  - Vertical space reclaimed in the User data panel: the Generate note now lives in the capture button's tooltip; "Use sample data" has a tooltip of its own (fixed 400-point generated sample, with a pointer to the capture mode for anything different); the CSV-columns note now shares the "Load pasted data" button's row (button 20%, note 80%).

## [3.0.19] - 2026-11-18
### Added
- **Fit Explorer (`resources/code/html_javascript/fpsr_fit.html`)**:
  - First release of the fit explorer — a port of the visualiser portion of `fpsr_visualiser.html` (same layout, engine panels, seeds and per-algorithm parameters, and global HPQ time-stretch controls), turned to fitting: one page of user-supplied data plotted against one page of FPS-R, loading the shared `fpsr_core_lib.js`.
  - Three local-only data doors — file picker, drag-and-drop zone, and paste box — reading CSV (`frame,value`, `time,value`, or `value`-only, header row allowed, non-numeric rows skipped and counted) with an optional `weight` column as a per-point deviation cost. Data never leaves the browser.
  - Paging by extent, not continuous scrolling: End Frame sets the full extent, the zoom slider sets the viewport size (with "Actual pixels" 1:1 and "Full extent" snap buttons), the scroll slider sets the window start, Start Frame anchors the FPS-R neighbourhood (data frame 0 aligns to it), and the seed slider scrubs FPS-R against the user curve as a phase offset (±extent, with a snap-to-zero button), still O(1) per frame.
  - Fit controls and read-only diagnostics: per-axis loss multipliers and thresholds (change-point tolerance in frames, jump-detection threshold as a share of range), curve opacity for both curves, and diagnostics for X loss, Y loss, combined and normalised loss, change-point match, plateau capture, mean holds, hold-histogram overlap, correlation, and the fitted least-squares stretch. The FPS-R curve is coloured on a green → amber → red ramp driven by the normalised loss.
  - No-data mode: FPS-R plots on its own under a red 60%-transparent "Upload or paste an empirical dataset" watermark, with the page roaming a 10,000-frame stretch and a faint grey scrub-0 reference curve, so scrolling and scrubbing can be tried before any data is loaded.
  - Frame ticks on absolute frame numbers with the standard 1-2-5 adaptive ladder (default interval 10 frames, with a sub-ticks checkbox), and faint horizontal gridlines at 0, 0.2, … 1.0 across the shared Y axis.
  - Visualiser / Validator dual mode pill; a collapsible "User-data profile" under Diagnostics (hold count and min / max / median / mean hold in frames, value min–max and mean — the timings to tune hold, reseed and switch intervals against); a collapsible "Mapping key" in the Validator panel that travels with the "best so far" readout; and a collapsible upload section that tucks away once data is loaded.
  - Loss numbers (X, Y, combined, and the normalised loss above the colour ramp) colour green when the loss falls and red when it rises, each remembering its previous value; info bubbles beside the Diagnostics heading explain every metric and the manuscript's realistic thresholds.
  - "New Seeds" and "Defaults" as separate transport buttons — New Seeds re-rolls the active engine's seeds, Defaults reverts only the active engine's parameters to the load-time defaults — and a "Copy Values" button that copies the current page of FPS-R values as a Python list.
  - A collapsible "Graph display options" frame directly above the viewport sliders, holding the tick options and both curve-opacity controls side by side, so opacity changes show in the plot immediately below as they are adjusted.
### Fixed
- **Shared Y axis**: both curves now plot in their true values on one axis (the union of the user and FPS-R ranges), with FPS-R drawn natively; previously the axis was the user range only and FPS-R was drawn through its fitted least-squares stretch, so a poor fit collapsed it to a thin band while the user curve filled the plot. The fitted stretch now lives only in the Y-loss score and diagnostics.
- **Scroll jitter and curve jumping**: redraws are throttled to one per animation frame (input handlers store the latest value only), so a slow refresh can no longer write a stale slider value back mid-drag; and the Y axis is built from the full data range, so scrolling no longer rescales the plot. The loss numbers were never affected — scoring reads the data values directly, never the drawing.
- **Seed-slider stutter and skipping**: the seed readout sat in the same flex row as the slider with no fixed width, so crossing a digit boundary (99 → 100, 999 → 1000) widened the readout by one character, shrank the track, and remapped the same pointer position to a different value. The readout now has a fixed width, so the track can never resize mid-drag.

## [3.0.18] - 2026-11-17
### Added
- **Modular JavaScript Runtime Library (`resources/code/html_javascript/fpsr_core_lib.js`)**:
  - Extracted all foundational mathematical routines, lookup tables (`FPSR_DEFAULT_SINE_WAVETABLE`), hashing primitives (`portable_rand_u64`), base generators (`fpsr_sm_base_js`, `fpsr_tm_base_js`, `fpsr_qs_base_js`, `fpsr_bd_base_js`), and wrapper LOD/HPQ analytic dispatchers into a standalone library file.
  - Decoupled the deterministic execution engine from canvas rendering and UI state, enabling external projects, test harnesses, and client apps to embed FPS-R via a lightweight `<script src="fpsr_core_lib.js"></script>` import.
- **Legacy URL Redirection Stub (`resources/code/html_javascript/fpsr_demo.html`)**:
  - Introduced a lightweight redirect stub at the former `fpsr_demo.html` location with immediate `<meta http-equiv="refresh">` and script fallbacks forwarding traffic to `fpsr_visualiser.html`, safeguarding existing bookmarks, hyperlinks, and external references.

### Changed
- **Visualizer Architecture & File Taxonomy**:
  - Renamed `fpsr_demo.html` to `fpsr_visualiser.html` to align naming conventions across project documentation and codebases while preserving full Git history.
  - Refactored `fpsr_visualiser.html` to ingest the new `fpsr_core_lib.js` dependency via script tag, isolating canvas animation, interaction controls, and parity validation logic from core generator math.
  - Updated repository markdown documents, guides (`fpsr_visualiser_guide.md`, `README.md`), and GitHub Pages entry-point links from `fpsr_demo.html` to `fpsr_visualiser.html`.


## [3.0.17] - 2026-11-08
> [!WARNING]
> **BREAKING CHANGE — Architectural Parameter Standardization, Decoupled Dual TM Phase Offsets, and Universal Value Seed Offsets**:
> This release unifies parameter taxonomy across all algorithms, replaces legacy "inner/outer" nesting terminology with clear rhythmic/phase roles, splits TM's hold offset into independent channels (`periodAOffset` and `periodBOffset`), and adds a dedicated hashing offset (`valueSeedOffset`) across SM, TM, and QS (matching BD). Function signatures, parameter orders, and resulting pseudo-random output sequences are modified relative to versions `<= 3.0.16`.

### Changed
- **Parameter Nomenclature Harmonization & Structural Taxonomy**:
  - Replaced ambiguous, implementation-leaking names (`seedInner`, `seedOuter`, `reseedInterval`) with functional temporal roles:
    - **Metronome / Sampling Controls**: `period`, `periodOffset`, `periodSwitch`, `periodSwitchOffset`.
    - **Plateau / Discretization Controls**: `holdMin`, `holdMax`, `holdOffset`.
  - Upgraded parameter types across base and wrapper functions from 32-bit `int` to `int64_t` for full 64-bit coordinate space determinism, and standardized `finalRandSwitch` to `int`.

- **Decoupled Dual Phase Offsets for Toggled Modulo (TM)**:
  - Replaced the single shared plateau offset (`seedOuter`) with two independent phase channels: **`periodAOffset`** and **`periodBOffset`**.
  - Allows Period A and Period B plateaus to align to independent coordinate lattices, unlocking asymmetric, polyrhythmic step patterns and significantly widening TM's expressive parameter space.

- **Universal Value Seed Offset (`valueSeedOffset`)**:
  - Added an independent `int64_t valueSeedOffset` to the hashing stage of **SM**, **TM**, and **QS**, standardizing behavior with Bitwise Decode (BD).
  - Enables multiple downstream targets or objects to share the exact same temporal cadence and jump timings while evaluating to completely distinct, uncorrelated pseudo-random value sequences.

### Parameter Migration Mapping

#### 1. Stacked Modulo (SM)
| Old Parameter (`<= 3.0.16`) | New Parameter (`3.0.17+`) | Type | Role |
| :--- | :--- | :--- | :--- |
| `frame` | `frame` | `int64_t` | Input frame coordinate |
| `minHold` | `holdMin` | `int64_t` | Minimum hold duration |
| `maxHold` | `holdMax` | `int64_t` | Maximum hold duration |
| `reseedInterval` | `period` | `int64_t` | Duration sampling interval |
| `seedInner` | `periodOffset` | `int64_t` | Duration sampling phase offset |
| `seedOuter` | `holdOffset` | `int64_t` | Held plateau phase offset |
| *(New parameter)* | **`valueSeedOffset`** | `int64_t` | Hashing seed decorrelator |
| `finalRandSwitch` | `finalRandSwitch` | `int` | Randomization bypass flag |

#### 2. Toggled Modulo (TM)
| Old Parameter (`<= 3.0.16`) | New Parameter (`3.0.17+`) | Type | Role |
| :--- | :--- | :--- | :--- |
| `frame` | `frame` | `int64_t` | Input frame coordinate |
| `periodA` | `periodA` | `int64_t` | First hold duration |
| `periodB` | `periodB` | `int64_t` | Second hold duration |
| `periodSwitch` | `periodSwitch` | `int64_t` | Duration toggle interval |
| `seedInner` | `periodSwitchOffset` | `int64_t` | Duration toggle clock phase offset |
| `seedOuter` *(shared)* | **`periodAOffset`** | `int64_t` | Plateau phase offset during Period A |
| *(Split channel)* | **`periodBOffset`** | `int64_t` | Plateau phase offset during Period B |
| *(New parameter)* | **`valueSeedOffset`** | `int64_t` | Hashing seed decorrelator |
| `finalRandSwitch` | `finalRandSwitch` | `int` | Randomization bypass flag |

#### 3. Quantised Switching (QS)
| Parameter | Type Updated | Role |
| :--- | :--- | :--- |
| `streamSwitchDur` | Promoted to `int64_t` | Stream switching cycle duration |
| `stream1QuantDur` | Promoted to `int64_t` | Stream 1 quantization hold duration |
| `stream2QuantDur` | Promoted to `int64_t` | Stream 2 quantization hold duration |
| **`valueSeedOffset`** | Added (`int64_t`) | Hashing seed decorrelator (placed before `finalRandSwitch`) |
| `finalRandSwitch` | Standardized to `int` | Randomization bypass flag |



## [3.0.16] - 2026-10-29
### Changed
- updated SM algorithms across C, Python, HTML.
  ```
      // Compute duration with explicit integer clamping:
      // floor only the dynamic delta, keeping minHold in int64 space.
      int64_t holdDuration = (int64_t)floor((double)minHold + rand_for_duration * (double)(maxHold - minHold));
  ```
- also in html fps-r visualiser, i removed the multiplier of 10000 from the seed sent to the final hash. removed from SM and TM. QS still needs to use it. this large number multiplier was a legacy hting, and no longer exists in the c_ref and python versions.

## [3.0.15] - 2026-10-24
### Changed
- Updated python functions in fpsr_algoAnalysis.ipynb notebook and fpsr_algorithms_wrap.py.
  - updated the QS to the latest wavetable paradigm, discarding the dependence on programmatic generation. with wavetable there is greater deterministic accuracy across platforms. updated fpsr_algoAnalysis.ipynb `fpsr_xx_get_details()` to conform to the python wrapper reference.

## [3.0.14] - 2026-10-11
### Changed
- **Two-Phase Headless ALU Benchmarking & JIT Stabilization (`fpsr_demo.html`)**:
  - Re-architected `runHeadlessEvaluation` into a two-phase decoupled routine:
    - **Phase 1 (Payload Generation & JIT Warm-up)**: Gathers unrounded 64-bit float streams into the `results` array untimed, pre-warming the JavaScript JIT compiler and allocating memory ahead of profiling.
    - **Phase 2 (Averaged Pure ALU Benchmark)**: Runs an untruncated 5-iteration loop (`BENCHMARK_RUNS = 5`) measuring arithmetic throughput using a scalar sink accumulator (`sink += val`) instead of dynamic heap allocations (`results.push()`), eliminating garbage collection spikes, dynamic array resizing overhead, and JIT dead-code elimination.
  - Returns the averaged mean latency per frame span (`total_ms / 5`), smoothing out mobile device clock jitter and thermal governor fluctuations while keeping capsule timing schemas 100% backward-compatible.
- **Asynchronous Status Feedback & Thread Yielding (`fpsr_demo.html`)**:
  - Converted `runHeadlessEvaluation` to an asynchronous routine with an `onStatusUpdate` callback.
  - Introduced cooperative thread yields (`await new Promise(r => setTimeout(r, 20))`) before each compute phase to allow the browser paint cycle to refresh the Testing Controls status bar.
  - Added real-time phased status indicators (`Evaluating ground-truth values...` followed by `Starting 5 benchmark runs...`) across both Master baseline initiation and Participant payload evaluation, providing responsive UI feedback during wide frame sweeps (e.g., 500,000 frames).

## [3.0.13] - 2026-10-10
### Changed
- **Visualizer Mode Navigation Streamlining (`fpsr_demo.html` & `fpsr_visualiser_guide.md`)**:
  - Refactored the top-level mode toggle buttons from noun labels (`Visualiser & Benchmark Mode` / `Validator Mode (Offline Parity)`) to balanced, imperative action-verb pairings: **`Visualise & Benchmark`** and **`Validate Parity`**.
  - Removed implicit trailing "Mode" suffixes and explanatory parenthetical clutter to establish clean typographical symmetry and modern segmented pill styling.
  - Synchronized toolbar step-by-step navigation instructions across all procedural guides in `fpsr_visualiser_guide.md`.
- **Visualizer Guide Restructuring (`resources/docs/fpsr_visualiser_guide.md`)**:
  - Reorganized standard workflows to cleanly separate visual canvas and benchmark diagnostics from headless validation:
    - **Workflow A**: Quick-Capture Visible Canvas (canvas pixel-width locking, frame rewind, and buffer clipboard export).
    - **Workflow B**: Throughput & LOD Compute Cost Benchmarking (profiling LOD 0/1/2 performance with MAX unconstrained batch loop).
    - **Workflow C**: HPQ Time-Dilation Analysis (verifying the threshold transition between Mode 1 Tape Varispeed and Mode 2 Telescopic Extension).
    - **Workflow D**: Headless Cross-Platform Parity Validation (formalized the asymmetric Master/Participant clipboard capsule workflow).
  - Streamlined Workflow D documentation by eliminating redundant procedural steps from the architectural overview and consolidating local (multi-browser) and remote (cross-device/network) execution into a unified headless workflow.
  - Clarified capsule payload responsibilities: lightweight Master Config Capsules (omitting values to enforce unbiased evaluation) versus comprehensive Participant Return Capsules (capturing unrounded 64-bit float streams and high-resolution ALU timings).
  - Explicitly defined the tri-state verdict engine rules: green-lit **`PARITY`** (bit-exact IEEE 754 float equality), red-lit **`DISPARITY`** (first diverging frame index and delta reporting), and grey-lit **`INVALID`** (parameter or time-dilation drift).

## [3.0.12] - 2026-10-08
### Changed
- **Full IEEE 754 Double-Precision Parity Validation (`fpsr_demo.html`)**:
  - Removed 6-decimal truncation (`toFixed(6)`) from `runHeadlessEvaluation`, preserving the full 53-bit significand precision (~15–17 decimal digits) of raw 64-bit floats in participant and master payload value arrays.
  - Updated Python export formatting helper (`formatNumberForPython`) to emit unrounded `double` string representations (`n.toString()`).
  - Strengthened strict equality checks in the Offline Parity Validator (`mVal !== pVal`) to verify genuine bit-for-bit parity across client engines (V8, SpiderMonkey, JavaScriptCore) rather than masked, rounded approximations.
  - *Note*: Validation session capsules captured on versions `<= 3.0.11` will report disparity against v3.0.12+ capsules due to the higher precision threshold.

## [3.0.11] - 2026-10-07
> [!WARNING]
> **BREAKING CHANGE — FPS-R Quantised Switching (QS) Output Vector Discontinuity**:
> Migrating QS from runtime trigonometric calculations (`Math.sin()`) to the static 1024-point unipolar wavetable (`fpsr_sample_wavetable`), standardizing phase to normalized cycles $[0.0, 1.0)$, and aligning the integer hash scalar to `1000000.0` alters the resulting pseudo-random output sequence relative to versions `<= 3.0.10`. Existing seeds/configurations for QS will produce different values. Cross-platform, cross-language bit-parity (C, Python, and JavaScript/Web) is strictly preserved from this release forward.

### Added
- **Embedded Static Unipolar Sine Wavetable (`fpsr_sine_lut_1024` / `FPSR_SINE_LUT_1024`)**:
  - Pre-baked and embedded a canonical 1024-point compile-time unipolar $[0.0, 1.0]$ sine wavetable into the C reference implementations (`fpsr_algo_base_reference.c` and `fpsr_algo_wrap_reference.c`), eliminating runtime dynamic allocation and initialization overhead.
  - Ported the pre-baked 1024-point static table to Python (`fpsr_algorithms.py` and `fpsr_algorithms_wrap.py`) and JavaScript (`fpsr_demo.html`) using `Float64Array` to guarantee cross-language bit-for-bit parity without runtime initialization.
- **Custom Wavetable Extension Interface (`FPSR_Wavetable`, `fpsr_custom_lut`)**:
  - Introduced a lightweight power-of-2 wavetable struct and developer drop-in extension zone across C and Python implementations, allowing arbitrary cyclical unipolar waveforms to serve as algorithmic keys.
- **Dual-Domain Curve Baking Utility**:
  - Updated the curve baking utility to simultaneously generate unipolar $[0.0, 1.0]$ and bipolar $[-1.0, 1.0]$ lookup tables.

### Changed
- **Quantised Switching (QS) Architecture & Pipeline Streamlining**:
  - Replaced runtime sine initialization (`initialize_sine_luts`) and multi-tier sine LOD switching with an optimized bitwise-modulo wavetable sampler (`fpsr_sample_wavetable`) across C, Python, and JavaScript (`fpsr_demo.html`).
  - Renamed `fpsr_qs` to `fpsr_qs_base` in Python and replaced `sine_lod_level` with an optional `wavetable` parameter across base and wrapper entry points.
  - Standardized QS stream quantization to sample directly from unipolar $[0.0, 1.0]$ data, removing redundant runtime bipolar-to-unipolar conversions (`* 0.5 + 0.5`).
  - Standardized all floating-point parameters, internal buffers, and `FPSR_Output` struct members on 64-bit `double` precision to guarantee bit-for-bit parity with Python and JavaScript engines.
  - Updated Python wrapper functions, sample scripts, and parity test call sites to match the new `fpsr_qs_base` entry point and arguments.
- **Interactive Visualizer & Offline Validator Parity (`fpsr_demo.html`)**:
  - Updated `fpsr_qs_base_js` to sample directly from `FPSR_DEFAULT_SINE_WAVETABLE` using cycle-normalized phase $[0.0, 1.0)$ and aligned the final random integer hash scalar from `100000.0` to `1000000.0`, matching the C and Python implementations.
  - Updated `fpsr_qs_get_details` to pass through the full QS output structure (`randVal`, `randStreams`, `selected_stream_idx`) and enforce signed 32-bit truncation (`BigInt.asIntN(32, ...)`) for HPQ gap seed infill.
  - Verified 100% bit-accurate parity across browser runtimes (Edge, Firefox, and VS Code Preview) via the built-in Offline Parity Validator ledger.
- **Lookup Table File Taxonomy**:
  - Renamed and split generated LUT source files to explicitly reflect unipolar vs. bipolar ranges and sample resolutions.

### Fixed
- **C Reference QS Detail Boundary Searches (`fpsr_algo_wrap_reference.c`)**:
  - Fixed change boundary probes in `fpsr_qs_get_details` that erroneously invoked `fpsr_sm_get_details` instead of `fpsr_qs_get_details`, ensuring LOD 1 and LOD 2 search routines reflect true QS dynamics.

### Removed
- Removed runtime dynamic LUT setup functions (`initialize_sine_luts`) and multi-tier sine LOD branching logic from C and Python implementations.
- Removed unused imports (`functools`, `struct`, `threading`) from Python scripts.

## [3.0.10] - 2026-10-07
### Changed
- **Documentation & User Guide (`resources/docs/fpsr_visualiser_guide.md`)**:
  - Revised Section 1 (Transport & Buffer Controls Overview) to document the decoupled transport controls:
    - Added dedicated definitions for the shuttle **Rewind** button versus the parameter-randomizing **Reset (New Seeds)** button.
    - Documented **Start Frame** (with quick `0` snap) and **End Frame / Buffer Size** (with `Native` canvas-width snap).
  - Updated Section 2 (Standard Workflows):
    - **Workflow A (Visible Canvas Quick-Capture)**: Updated steps to incorporate `Native` buffer snapping, `0` quick-reset, and shutter rewind.
    - **Workflow B (Deterministic Parity Testing)**: Split into two formal verification methods:
      - *Method 1 (Bounded Visualizer Capture)*: Manual frame-bounded sequence capture with non-continuous buffer pauses.
      - *Method 2 (Headless Parity Validator)*: Automated cross-device test suite utilizing Master Config Capsules, Participant Payload Capsules, and clipboard ledger aggregation.

## [3.0.9] - 2026-10-06
### Added
- **Interactive Offline Parity Validator (`fpsr_demo.html`)**:
  - Introduced a top-level mode switch between **Visualiser & Benchmark Mode** and **Validator Mode (Offline Parity)**.
  - Implemented headless batch evaluation (`runHeadlessEvaluation`) measuring cross-platform execution timings in milliseconds using high-resolution timers (`performance.now()`).
  - Added JSON **Config Capsule** generation (lightweight, omitting raw evaluations) and **Participant Payload** generation (including full evaluated sequence arrays and benchmark timings).
  - Integrated dynamic tri-state evaluation (**PARITY**, **DISPARITY**, and **INVALID**) comparing participant payloads against the master baseline across engine identity, frame boundaries, HPQ time settings, individual parameters, and strict bit-level value identity.
  - Built a session ledger supporting individual participant additions, session array export/import for multi-device test suites, individual card removal, and complete session clearing.
- **Dedicated Dual-Status Bar Architecture (`fpsr_demo.html`)**:
  - Deployed two distinct, contextual status bars with live pulse indicators and localized timestamps:
    - **Testing Controls Status Bar**: Positioned immediately below Master and Participant actions for immediate confirmation of configuration copy and evaluation runs.
    - **Validation Session Status Bar**: Positioned directly beneath the ledger toolbar and above the participant cards, maintaining proximity regardless of ledger length.

### Changed
- **Transport Bar & Master Symmetrical UX (`fpsr_demo.html`)**:
  - Decoupled the **Rewind** action from the timeline boundaries into a dedicated shuttle transport button.
  - Paired **Start Frame** (with quick `0` reset) and **End Frame / Buffer Size** (with `Native` snap) with explicit tooltips detailing snap destinations and buffer sampling behavior.
  - Redesigned the Master Testing Controls panel from redundant input text boxes into a synchronized, read-only metadata bar (`Engine`, `Range`, `Total Frames`) with an **Adjust in Visualizer** quick-jump shortcut.
  - Replaced fixed Master identity with symmetrical **Master ID** (default `"000"`) and **Description** (default `"[Master] <Platform>"`) mirroring participant metadata fields.
  - Automatically synchronize Master range bounds from the Visualizer's `Start Frame` and `End Frame` whenever entering Validator mode or clicking **Initiate & Copy Master Config**.
- **Performance Benchmarking & Payload Optimization (`fpsr_demo.html`)**:
  - Master's copied **Config Capsule** now omits value arrays and timings to keep shared payloads lightweight, while preserving them locally in-memory for the baseline card.
  - Participant payloads now record and display `benchmark_timing` (float in ms) on ledger cards for immediate client profiling and comparison.

### Fixed
- **Validator Execution & Clipboard Parsing (`fpsr_demo.html`)**:
  - Fixed an unhandled `TypeError` in `runHeadlessEvaluation` when accessing benchmark timings, ensuring smooth payload generation and status bar notifications.
  - Resolved an issue where modal `confirm()` dialogues blocked in sandboxed webviews prevented the session ledger from clearing.
  - Fixed false-positive `INVALID` flags by adding type coercion and explicit tolerance checks for numeric parameter comparisons and providing descriptive diagnostic error messages when config capsules are pasted without prior evaluation.


## [3.0.8] - 2026-09-23
### Changed
- **HPQ Anchor Persistence Taxonomy & Architectural Clarification (`varispeed_hold_block_count`)**:
  - Unified comments, parameter docstrings, and UI tooltips across C (`fpsr_algo_wrap_reference.c`), Python (`fpsr_algorithms_wrap.py`), and the HTML visualizer (`fpsr_demo.html`) to formally define the three distinct operational regimes of the HPQ continuum:
    - **`-1` (Pure Tape Varispeed / Metrology Mode)**: Ground-truth anchors hold indefinitely across stretched gaps; provides 100% strict 1:1 metric alignment against unscaled baseline curves.
    - **`>= 1` (Phrased Anchor + Infill / Grace Period)**: Preserves the master anchor milestone over $N$ full runway blocks (`seg_block_length`) before smoothly shattering into generative procedural sub-phrasing, eliminating single-frame "needle glitch" transients.
    - **`0` (Alternate Timeline / Obfuscation Mode)**: Emits zero anchor blocks, immediately substituting procedural sub-seeds across the entire gap. "Paints over the original painting" by leaving no trace of the original values at their underlying frames while strictly preserving the macro-rhythm temporal grid.
- **Visualizer HPQ Parity (`fpsr_demo.html`)**:
  - Updated the Global HPQ Time Controls panel to expose `varispeed_hold_block_count` alongside `frame_multiplier` and `seg_block_length`.
  - Added descriptive parameter tooltips explaining anchor persistence, infinite holds, and alternate-timeline obfuscation.
  - Linked global reset controls to restore default anchor persistence (`1`) alongside runway block length (`5`) and playback speed (`1.0x`).


## [3.0.7] - 2026-09-22
### Added
- **Frame-Accurate Test Vector & Buffer Capture (`fpsr_demo.html`)**:
  - **Custom Start-Frame Rewind**: Added a numerical target frame input box beside the Rewind button along with a dedicated `0` quick-reset button, enabling deterministic timeline jumps to arbitrary offsets (e.g. frame `1001`). For stateful models (Legacy Paradigms A and B), Rewind automatically fast-forwards simulation from frame 0 up to target frame $N$ to preserve exact state alignment.
  - **Buffer Sample Size & Native Snap**: Added an editable `Buffer Size` input field with an adjacent `Native` button that binds the internal evaluation history buffer to `canvas.clientWidth` or allows custom user sample spans (e.g. 750 or 1000 frames).
  - **Continuous vs Single-Page Capture Toggle**: Added a `Continuous Scroll` checkbox. When enabled, the timeline scrolls continuously; when disabled, the visualizer generates exactly the specified `Buffer Size` samples and automatically pauses/freezes, locking the rolling **FPS-R Evals/Sec** meter and buffer for clipboard export.
- **Workflow & Testing Documentation (`resources/docs/fpsr_visualiser_guide.md`)**:
  - Authored a comprehensive user and verification guide documenting standard workflows:
    - Visible canvas quick-capture.
    - Deterministic cross-browser/cross-platform parity testing using synchronized start frames and buffer bounds.
    - LOD 0/1/2 throughput profiling under unconstrained MAX mode.
    - HPQ Phase 1 (Varispeed) vs Phase 2 (Telescopic Extension) time-dilation boundary validation.

### Changed
- **Visualizer Branding & UI Ergonomics (`fpsr_demo.html`)**:
  - Retitled application to **FPS-R Evaluation & Visualisation Lab** with an expanded sub-header framing it as a comparative testbed across stateless FPS-R, legacy state machines, and continuous spatial noise.
  - Enabled horizontal touch-scrolling (`overflow-x-auto`, `flex-shrink-0`) on algorithm tabs to ensure complete visibility and accessibility on mobile and narrow viewports.
  - Updated global reset handler to clear rewind target frame to 0 alongside algorithm seeds and LOD levels.


## [3.0.6] - 2026-09-14
### Added
- **Level of Detail (LOD) System (`fpsr_demo.html`)**:
  - Added dedicated LOD control sliders (0–2) to each FPS-R algorithm panel (SM, TM, QS, BD).
  - Ported the reference analytical LOD pipeline from `fpsr_algo_wrap_reference.c` into JavaScript:
    - **LOD 0**: Pure scalar evaluation (`randVal`).
    - **LOD 1**: Step-difference jump detection against $t - 1$ (`has_changed`, `randVal_previous`).
    - **LOD 2**: Two-phase boundary search (`findChangeBoundary`) using exponential probing followed by binary search to locate temporal anchor frames (`last_changed_frame`, `next_changed_frame`, `randVal_next_changed_frame`) and compute normalized `hold_progress` ($[0.0, 1.0]$).
  - Added algorithm-specific wrapper functions (`fpsr_sm_get_details`, `fpsr_tm_get_details`, `fpsr_qs_get_details`, `fpsr_bd_get_details`) fusing HPQ time coordinate remapping (Tape Varispeed & Telescopic Extension) with the LOD evaluation decorator.

### Changed
- **Visualizer Architecture (`fpsr_demo.html`)**:
  - Decentralized HPQ time scaling out of the monolithic `getFpsrValue` function into each respective algorithm's wrapper function, mirroring the C reference architecture.
  - Replaced `routeToBaseFunction` with a unified evaluation dispatcher (`getFpsrDetails`), enabling live profiling of the computational cost differences between LOD 0, LOD 1, and LOD 2 via the rolling **FPS-R Evals/Sec** meter.
  - Updated UI reset handler and parameter ingestion to preserve and reset algorithm-specific LOD slider levels.

## [3.0.5] - 2026-09-11
### Added
- **Visualizer Benchmarks (`fpsr_visualiser_metrics.md`)**:
  - Added benchmark profiles and detailed descriptions for Legacy Paradigm A (The Pre-Calculated Accumulator), Stateless Perlin, and Stateless Worley, detailing their mechanics and primary parameters impacting compute.
  - Included mobile performance metrics on Android Chrome across all algorithm variants and BD stream/blocksize permutations.

### Changed
- **Visualizer Benchmarks (`fpsr_visualiser_metrics.md`)**:
  - Renamed the baseline legacy entry to Legacy Paradigm B (The Continuous Coin-Flip) to align with visualizer comparison models.
  - Refreshed all approximate performance throughput metrics (k/s) across VS Code Preview, Chrome, Firefox, and Android Chrome.
  - Updated and populated the cross-platform consolidated metrics table, standardizing naming with FPS-R prefixes (`FPS-R SM`, `FPS-R TM`, `FPS-R QS`, `FPS-R BD`) and comparison models for clear identification.

## [3.0.4] - 2026-09-10
### Added
- **Visualizer Comparison Models (`fpsr_demo.html`)**:
    - **Legacy Paradigm A (The Pre-Calculated Accumulator)**: Added an interactive tab and control panel demonstrating the classic dual-draw state machine (`MINHOLDFRAMES`, `MAXHOLDFRAMES`). Pre-computes `next_jump_frame` and holds in memory until the clock catches up, illustrating $O(N)$ forward-only dependency (reverse playback and HPQ time controls disabled).
    - **Stateless Spatial Noise (Perlin & Worley)**: Added interactive demonstration tabs exploring the topological mismatch of forcing continuous spatial gradients into discrete temporal phrasing:
        - **Stateless Perlin**: 1D Perlin noise with quintic polynomial interpolation ($6t^5 - 15t^4 + 10t^3$), fractional Brownian motion (0–10 octaves), frequency multipliers, per-octave incremental offsets, persistence, and post-process active quantization (`floor(noise * steps)`).
        - **Stateless Worley**: 1D Cellular/Worley noise evaluating feature point distances across cell neighborhoods. Supports F1, F2, and F2-F1 metrics, multi-octave fBm, and post-process quantization.
        - Both spatial noise generators demonstrate native $O(1)$ bidirectional scrubbability (reverse enabled) while deliberately disabling HPQ controls due to the absence of discrete modular anchor boundaries.
### Changed
- **Visualizer (`fpsr_demo.html`)**:
    - Renamed the previous single "Legacy Stateful" tab to **Legacy Paradigm B (The Continuous Coin-Flip)** with updated mechanistic documentation explaining the Tier 2 probability grind and rapid geometric decay beyond `MINHOLDFRAMES`.
    - Tab switching logic updated to handle mode-specific capability restrictions across legacy stateful ($O(N)$ forward-only) and stateless spatial ($O(1)$ scrubbable, no HPQ anchors) generators.
### Fixed
- **Visualizer (`fpsr_demo.html`)**:
    - Fixed a state-retention bug on the Rewind transport button where Legacy Paradigms A and B maintained stale future jump timestamps (`next_jump_frame`, `last_jump_frame`) and held values instead of resetting to frame 0, causing the playhead to freeze on old values until catching up to the previous position.

## [3.0.3] - 2026-09-08
### Changed
- renamed base function fpsr_bd to fpsr_bd_base to match the naming convention of other base functions (fpsr_sm_base, fpsr_tm_base, fpsr_qs_base). This change improves clarity and consistency across the FPS-R algorithm implementations. The change is reflected in 
    - the C reference, Python, and Jupyter Notebook implementations, as well as the online visualizer.

## [3.0.2] - 2026-08-07
### Changed
- Algorithm Analysis Jupyter Notebook (`resources\code\data_analysis\fpsr_algoAnalysis.ipynb`)
    - Updated the FPSR analysis notebook to print per-sequence jump counts and jump frequency percentages after held-step calculations (e.g., `random.random()`, `Portable-Rand`, and FPS-R variants). This makes the notebook output easier to compare across generators without relying only on plots.
- Visualizer (`resources/code/html_javascript/fpsr_demo.html`)
    - Reworked the FPS-R demo controls by moving the transport bar up under the canvas and adding a dedicated speed/performance panel. The animation loop now supports adjustable playback speed, an unconstrained max mode, and a rolling evaluations-per-second display so users can both navigate and benchmark the demo more effectively.
    - Added a 'Legacy Stateful (Comparison)' tab to the FPSR demo that implements the classic hold-and-jump stateful accumulator loop. Includes UI panel with minHoldFrames and jumpProbability controls, disables reverse playback and HPQ time controls when active (since stateful memory cannot step backward), and resets legacy state variables on param changes.
    - Updated the demo playback loop so MAX speed mode now runs with a time-budgeted compute window per frame (instead of a fixed step count), improving uncapped playback responsiveness while keeping standard slider-based stepping behavior unchanged.
    - Changed the default BD algorithm parameters in the demo to a more balanced configuration (streamCount=2, blockSize=64) for better BD performance that still demonstrates its unique jump/twitch behavior. The previous streamCount=7 was unnecessarily heavy for the demo making BD appear much slower than the other algorithms.
- FPS-R Visualiser Performance Metrics(`resources\code\html_javascript\benchmmarks\fpsr_visualiser_metrics.md`)
    - Documented observed FPS-R visualizer throughput metrics in a new benchmark markdown file, including Bitwise Decode stream/blocksize breakdowns. 

## [3.0.1] - 2025-01-14

### Changed
- `resources/readme/FPSR_Unifying_Theory.md`
    - Expanded the theoretical foundation with concrete, multi-level analogies that make abstract concepts more accessible
    - Strengthened the argument that "hold-then-break" is the fundamental, recursive signature of how work, thought, and all biological activity unfolds
    - Enhanced the connection between abstract theory and observable reality through biological evidence


## [3.0.0] - 2025-11-11

### Major Release Summary
This major release represents a significant evolution of the FPS-R framework from v1.0.0 to v3.0.0, introducing groundbreaking features and comprehensive improvements that fundamentally expand the framework's capabilities.

### Highlights

#### 1. **New FPS-R Bitwise Decode (BD) Algorithm** 
The crown jewel of this release - a fourth algorithm that uses bit-flipping mechanics to create the most expressive FPS-R algorithm to date. BD offers unparalleled combinatory possibilities through its implemented parameters, producing quirky jumps and twitches that make it ideal for highly dynamic procedural generation.
- Implemented across C, Python, and Jupyter Notebook environments
- Features in the online visualizer for interactive exploration
- Achieves even output distribution comparable to SM and TM algorithms
- Performance: 3.0-6.2 seconds for 100,000 frames (depending on stream count)

#### 2. **Wrapper Versions for Rich Analytical Output** 
Complete wrapper implementations in both C and Python that transform FPS-R from a pure generator into a comprehensive analytical tool:
- **`has_changed`**: Binary indicator when output values jump
- **`hold_progress`**: Normalized progress (0.0-1.0) through current hold duration
- **`last_changed_frame`** and **`next_changed_frame`**: Temporal anchors for hold periods
- **Level-of-Detail (LOD) System**: Three tiers (0, 1, 2) for performance vs. detail trade-offs
- **Hierarchical Phrased Quantisation (HPQ)**: Revolutionary time-scaling with frame_multiplier
  - Two-tier stretch logic: "Tape Varispeed" (anchor) + "Telescopic Extension" (generative)
  - Intuitive playback speed convention: <1.0 for slow-motion, >1.0 for fast-motion
  - Segment block length control for time-stretched content

#### 3. **Online HTML/JavaScript Visualizer** 
Interactive web-based demonstration of all four FPS-R algorithms, hosted on GitHub Pages:
- Real-time visualization of SM, TM, QS, and BD algorithms
- Global HPQ Time Controls with playback speed manipulation
- Snap-to-value slider logic for precise control
- Deep-copy parameter handling with structuredClone() for correct BigInt support
- [Explore the live visualizer](https://patwooky.github.io/fpsr/resources/code/html_javascript/fpsr_demo.html)

#### 4. **FPS-R Profile Output Analysis** 
Comprehensive data analysis tools and documentation that reveal the "fingerprint" of each algorithm:
- **Jupyter Notebook** (`fpsr_algoAnalysis.ipynb`): Interactive analysis of all algorithms across 400+ time-steps
- **Visual Documentation**: 
  - Output value graphs (blue lines with red jump indicators)
  - Held steps graphs (time axis analysis)
  - Distribution graphs showing output characteristics
- **Performance Metrics**: Timing comparisons for 100,000 frames across all algorithms
- **README Integration**: Detailed explanations with embedded graphs for immediate understanding

### Additional Major Improvements

#### Enhanced Determinism and Cross-Platform Parity
- **Thread-safe sine lookup tables (LUTs)**: Platform-agnostic initialization for consistent results
- **Bit-for-bit parity**: C and Python implementations produce identical outputs
- **Flexible sine level-of-detail system**: Multiple LOD levels for performance optimization
- **FPSR_INFLATION_FACTOR**: Internal scaling for absolute determinism in timing calculations
- **Comprehensive overflow checks**: Robust memory allocation and bounds checking

#### Breaking Changes and Refinements
- **SM/TM Output Change (v2.0.4)**: Removed 100000ULL multiplier for theoretical purity in hashing
- **QS Stream Normalization (v1.0.1)**: Outputs normalized to 0-1 range (from -1 to 1) for consistency
- **Inverted frame_multiplier Convention (v2.0.7)**: Matches intuitive "playback speed" expectations

#### License Change
- **Apache 2.0 License**: Changed from MIT License to facilitate easier collaboration and adoption

### Changed
All changes from v2.0.0 through v2.0.9 are consolidated in this major release. See individual version entries below for detailed change logs.

### Commit Hash
Release commit: `64b6fa1`

---
## [2.0.9] - 2025-11-06
## Changed
- `code/data_analysis/fpsr_algoAnalysis.ipynb`
    - Refactored:
        - Made helper functions deterministic,
        - Added sine LUTs,
        - Updated all FPS-R base algorithm implementations for clarity and portability.
    - Added FPS-R Bitwise Decode (BD) algorithm
    - enhanced Quantised Switching (QS) logic. 
    - Improved code comments and structure for maintainability.
    - restored missing comment blocks from the main `fpsr_algorithms_wrap.py` file.
- `fpsr_algorithms_wrap_reference.c`
    - `fpsr_xx_get_details()` functions have abbreviated comments like `... algo params ...`. Replaced it with meaningful and parameter descriptions.
- Expanded and clarified the README with detailed explanations and new images for FPS-R algorithm output analysis. 

## [2.0.8] - 2025-11-05
## Changed
- `fpsr_algorithms_base_reference.c` and `fpsr_algorithms_wrap_reference.c`
    - Add thread-safe sine lookup tables with platform-specific initialization
    - Align Python FPSR algorithms with C reference implementation for deterministic parity
    - Fix quantization seeding logic in fpsr_qs to preserve level information
    - Add comprehensive overflow checks in fpsr_bd memory allocation
    - Implement flexible sine level-of-detail Look-up Table system for fpsr_qs
    - Remove incorrect seed multipliers in fpsr_sm and fpsr_tm to match C canonical logic
    - Update test parameters in main() to match C reference for direct comparison
- `fpsr_algorithms.py`
    - Add thread-safe sine lookup tables (LUTs) with platform-agnostic initialization
    - Rename fpsr_sm and fpsr_tm to fpsr_sm_base and fpsr_tm_base for C reference alignment
    - Implement flexible sine level-of-detail system in fpsr_qs with sine_lod_level parameter
    - Update hashing logic in fpsr_qs to use floor-based multiplier instead of struct.pack
    - Fix quantization seeding and add overflow guards in fpsr_qs

## Added
- `fpsr_algorithms_wrap.py`
    - ported the `wrap` version over from C

---
## [2.0.7] - 2025-11-04
## Changed
- `fpsr_algorithms_wrap_reference.c` 
    - **Major Refactor: Replaced "Fractal Coherence" with "Hierarchical Phrased Quantisation" (HPQ)**: The "fractal zoom" logic from `[2.0.6]` was found to be musically incoherent. It caused a chaotic "flicker" of values when time was stretched, rather than "stretching" the phrase. It has been completely replaced by the new, constructive HPQ algorithm.
    - **Added `seg_block_length` Parameter**: All _get_details functions now accept an int seg_block_length. This new parameter defines a "runway" or "chunk size" for quantizing time.
    - **New Two-Tier Stretch Logic (HPQ)**: The new algorithm for slow-motion (`frame_multiplier < 1.0`) is a two-mode system:
        - **Tier 1: "Tape Varispeed" (Anchor Block)**: For simple stretches (`segment_index == 0`), the logic now **repeats the `master_frame`'s value**. This provides the intuitive, musically-preserve "tape stretch" effect that was previously missing.
        - **Tier 2: "Telescopic Extension" (Generative Blocks)**: For extreme stretches (`segment_index > 0`), the algorithm generates a unique `gap_seed` for each new "runway" block. It then calls the `_base` function using the `local_progress_in_segment` as the frame input, generating new, coherent, and fully-phrased content.
    - **Inverted frame_multiplier Convention**: The `frame_multiplier` logic has been inverted to match the common, intuitive "playback speed" convention:
        - `frame_multiplier < 1.0` is now **Slow-Motion (Time Stretch)**.
        - `frame_multiplier > 1.0` is now **Fast-Motion (Time Compression)**.
    - **Simplified `LOD 2` Logic**: As a direct result of the HPQ refactor, the `hold_progress` calculation is no longer based on complex scaled math. It is now a simple, robust, linear percentage calculated purely on the "Application Timeline" (`(frame - last) / (next - last)`).
    - **Removed `_get_hierarchical_seed`**: This function, central to the old "fractal" model, is no longer needed by HPQ and has been deleted.
- `fpsr_demo.html`
    - **Propagated HPQ Frame_Multilpier logic to HTML visualiser**: HTML visualiser now features `Global HPQ Time Controls` section that features
        - **Playback speed `frame_multiplier`**: The speed that the "Application Timeline" (visualizer) plays back the "Content Timeline" (algorithm). Values `< 1.0` are Slow-Motion (stretch), and values `> 1.0` are Fast-Motion (compress).
        - **Segment Length `seg_block_length`**: The "runway" size for time-stretched segments. This defines the duration (in application frames) of the Tier 1 "Tape Varispeed" (hold) before the Tier 2 "Generative Extension" (new phrase) logic is triggered.
    - **Added UI features for `frame_multiplier`**:
        - Implemented "snap-to-value" logic for the slider, making it easy to select common increments like `0.25`, `0.5`, `1.0`, etc.
        - Added a "1.0x" reset button for instantly returning to normal speed.
    - Fixed `BigInt` error: Replaced the `JSON.stringify` copy method (which crashes on `BigInt`) with `structuredClone()` to correctly deep-copy parameters for the Tier 2 generative logic.

---
## [2.0.6] - 2025-10-30
### Changed
- `fpsr_algorithms_wrap_reference.c` 
    - **Added `frame_multiplier` and Hierarchical Time:** All `_get_details` wrappers now support time scaling.
    - Instead of repeating values, slowing down (`frame_multiplier > 1.0`) now "zooms in," procedurally generating new, consistent detail in the gaps between the original frames.
    - `LOD 2` search logic was updated to use recursive calls, allowing it to find change-points on this new, non-linear timeline.

---
## [2.0.5] - 2025-10-26
### Added
- A new html visualiser of the four FPS-R algorithms! Check it out here! [FPS-R Algorithms Visualiser on GitHub Pages](https://patwooky.github.io/fpsr/resources/code/html_javascript/fpsr_demo.html) ← interact with the page
[FPS-R Algorithms Visualiser in this Repo](resources/code/html_javascript/fpsr_visualiser.html) ← view the code

### Changed
- `fpsr_algorithms_wrap_reference.c` 
    - moved to `./resources/code/C_reference` 
    - renamed to `fpsr_algo_wrap_reference.c`
    - the wrapped versions are working now, including the newly included BD.


---
## [2.0.4] - 2025-10-20
### Changed
- **Breaking Change**:
Changed the SM and TM output. In previous versions, the final stage where the seed was multiplied by a very large number (`100000ULL`) before being passed to `portable_rand_u64()`. This number is now removed, and this final number would be directly passed to `portable_rand_u64()`. This improves the theoretical purity of the hashing step.

---
## [2.0.3] - 2025-10-19
### Added
- an exciting addition of a **_fourth_** algorithm to the FPS-R framework, the **FPS-R: Bitwise Decode**.
- Updated Development Journal on the origins. [Read Here](./resources/readme/FPSR_Origins_Journal_Reflections.md#a-fourth-algorithm---deeper-into-the-bits-bitwise-decode)
- Updated reference C (`fpsr_algorithms_reference.c`) code, and Python code (`fpsr_algorithms.py`)

---
## [2.0.2] - 2025-09-21
### Added
- an English podcast style introduction to FPS-R

### Changed
- updated `README.md`, `README-CH.md`
- the wrapper functions are not working yet. C and Houdini `_wrap` have been moved to `./resources/code/_WIP`

---
## [2.0.1] - 2025-09-14
### Added 
- A wrapper version of each FPS-R function (SM, TM, QS):
    - enables rich analytic information on function output:
        - `has_changed` checking with the value output of previous frame, returning `1` or `True` if value has changed or "jumped"
        - `hold_progress` Normalized progress (0.0 to 1.0) through the current hold duration.
        - `last_changed_frame` and `next_changed_frame` The frame number where the current hold period began or will jump, respectively.
        - QS output
            - `randStreams[]` output of streams 1 and 2
            - `selected_stream` the index of the selected stream in `randStreams` array
    - **Level-of-Detail (LOD)**
        - **0** - directly call the existing "base" algorithms
        - **1** - gets the `has_changed` by checking the output has jumped from the previous time step
        - **2** - getting the full range of rich outputs stated above
    - **time-scaling** allows a **dynamic scaling of the algorithm's internal timeline** via the frame_multiplier argument, enabling tempo changes without altering the core rhythm. 
- Higher Level of Bit-for-Bit Determinism, Robustness and Optimisation
    - **double precision** using 64-bit memory allocation for floats in C.
    - A new `initialize_sine_luts()` **function** that is called once at program startup to pre-populate the sine lookup tables. Failure to do so will result in undefined behavior or fallback to less deterministic `sin()` calls.
    - **baked sine curve** with multiple levels of detail (LOD) on sample count.
        - performance
            - **performed once per session** the sine function is sampled and baked at various predefined resolutions _only once_ at the beginning storing the samples as a global constant. the results will be reused through look-up at interpolation.
            - side-steps the costly sin()
            - provides deterministic values even at very small increments.
        - increased deterministic accuracy through bit-for-bit repeatability as a source of truth through the baked sine curve.
        - **The `portable_rand()` function now utilizes the highest precision baked sine curve (LUT)** for its internal sine calculations, further enhancing its bit-for-bit determinism and robustness across all platforms.
    - All **time-based integer parameters** (e.g., `minHold`, `maxHold`, `reseedInterval`, `periodA`, `periodB`, `periodSwitch`, `streamsOffset`, `quantOffsets`) are now **internally scaled by** `FPSR_INFLATION_FACTOR` within the base algorithms to match the high-resolution `int_frame` timeline. This ensures absolute, bit-for-bit determinism for all modulo and timing calculations.
    - For Quantised Switching (QS), `baseWaveFreq` and `stream2FreqMult` are **internally deflated** by `FPSR_INFLATION_FACTOR` to correctly apply frequencies to the high-resolution `int_frame` timeline, preventing underflow and maintaining deterministic oscillation.
    - currently only available for C (canonical reference). Will update the ported versions progressively.

---
## [2.0.0] - 2025-09-13
### Added 
- `(root)/resources/code/data_analysis/fpsr_algoAnalysis.ipynb`, 
    - a jupyter notebook that provides the following analysis:
        - output of each algorithm, profiling each algorithm's "fingerprint" across 400 time-steps.
        - the distribution of output values over incremental steps
        - a "held-frames" graph that describes the number of held frames every time the output values jump.

### Changed
- Changed the licensing to Apache 2.0 License. Makes it easier for collaboration and adoption.
- updated all documentation and code to reflect the new Apache 2.0 License.


---
## [1.0.2] - 2025-09-05

### Added
- Unreal Engine 5.6 Project File. 
    - contains 1 level and 3 shader, 3 material intances for the three FPS-R algorithms: SM, TM and QS.

---
## [1.0.1] - 2025-09-04

### Changed
- FPS-R QS implementations across all languages
    - streams 1 and 2 used to output `sin()` results that were -1 to 1. This has been normalised to 0 to 1 range.
        - this range is in consistent with many other noise generators (eg, worely, simlpex, perlin).
        - -1 to 1 when gone through quantisation, will result in double the number of quantised levels than intended.
    - **_This will break output consistency with prior versions. Please take note._**

### Fixed
- Maya Mel code implementation was using C-style casts 
    eg `(int)(3.33 + 5.0)`
    this has been changed to `int(3.33 + 5.0)`

---
## [1.0.0] - 2025-08-14

### Added
- Initial Release v1.0.0
- MIT Software License
- Initial C reference implementations for the FPS-R algorithms (SM, TM, QS).
    Also including these ports:
    - GLSL
    - Python, (also Jupyter Notebook)
    - WebGL
    - Houdini Vex
    - Maya Mel
    - After Effects (Javascript)
- Comprehensive documentation including a manifesto (`README.md`), applications guide (`FPSR_Applications.md`), and unifying theory (`FPSR_Unifying_Theory.md`).
- A portable pseudo-random number generator (`portable_rand`) to ensure deterministic results across different platforms.

---
<!-- entry template -->
## [1.0.0] - yyyy-mm-dd

### Added
- N/A

### Changed
- N/A

### Removed
- N/A

### Fixed
- N/A