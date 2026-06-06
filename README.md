# mf_sc_noise

A MayaFlux community module providing three generator nodes inspired by SuperCollider UGens that are not derivable cleanly from `Kinesis::Stochastic` or any existing generator in core.

This module is the reference example for how a community module is structured. It is not a compatibility layer and does not attempt to replicate SC semantics exactly. The nodes are MayaFlux-native: they inherit `Generator`, live in `MayaFlux::Nodes::Generator`, follow the same modulator, state save/restore, and notify_tick conventions as Sine, Impulse, and Random, and compose identically in the node graph.

---

## What belongs in a community module

A node belongs downstream when it is too specific, too opinionated, or too narrowly useful to earn a place in core under the three-caller rule. The nodes here are SC-paradigm patterns with well-known names. Upstreaming them would impose that naming and framing on every MayaFlux user. Keeping them here makes them available without that cost.

The corollary: if you build something in a community module and it turns out three unrelated callers inside core would benefit from it, it belongs upstream. Community is not a dumping ground; it is a staging area for things that are genuinely scoped.

---

## Structure

```
mf_sc_noise/
    mf_sc_noise.cmake       # CMake module definition
    src/
        Dust.hpp
        Dust.cpp
        LerpNoise.hpp
        LerpNoise.cpp
        Crackle.hpp
        Crackle.cpp
```

All types live in `MayaFlux::Nodes::Generator`. There is no wrapper namespace, no `MFCommunity` prefix. A community module is out-of-tree by placement, not out-of-scope by convention.

---

## Nodes

### `Dust`

Poisson point process sampled at `m_timing_rate`. On each sample the probability of a non-zero output is `density / timing_rate`. When a hit occurs the output is a uniform random amplitude; all other samples produce exactly `0.0`.

Distinct from `Random`: `Random` produces a value on every sample from a distribution. `Dust` produces zero almost always. The temporal sparsity is the signal, not the amplitude.

`density` maps onto `m_frequency` (Hz). `set_frequency()` and `set_density()` are aliases, making `Dust` composable with any node that drives a frequency input.

```cpp
// 200 impulses per second, bipolar, half amplitude
auto dust = std::make_shared<Dust>(200.0F, DustPolarity::BIPOLAR, 0.5);
dust->seed(42); // deterministic stream

// use as a trigger source into a downstream node
dust >> my_processor;
```

**Parameters**

- `density` - average impulses per second, maps to `m_frequency`
- `polarity` - `UNIPOLAR`: amplitudes in `(0, 1]`; `BIPOLAR`: amplitudes in `[-1, 1] \ {0}`
- `amplitude` - peak scaling applied after polarity

---

### `LerpNoise`

Sub-audio-rate random value generator. Draws a new uniform target from `Kinesis::Stochastic` every `1/frequency` seconds. Between draws the output is interpolated according to `LerpMode`.

Unlike `Random`, which fires every sample. Unlike Brownian motion in `Stochastic`, targets are independent draws, so output is bounded with no drift.

```cpp
// slow quadratic noise at 4 Hz for filter cutoff modulation
auto mod = std::make_shared<LerpNoise>(4.0F, LerpMode::QUADRATIC);

// step mode: holds value for the full interval, then snaps
auto step = std::make_shared<LerpNoise>(8.0F, LerpMode::STEP);
step->seed(7);
```

**`LerpMode`**

- `STEP` - holds the current target for the full interval, then snaps to the next draw
- `LINEAR` - linearly interpolates from the previous target to the current target over the interval
- `QUADRATIC` - smoothstep curve (`3t^2 - 2t^3`) between targets; first derivative is continuous at boundaries

**Parameters**

- `frequency` - rate at which new targets are drawn, in Hz
- `mode` - interpolation mode, switchable at runtime via `set_mode()`
- `amplitude` - output scaling; pre-scale range is `[-1, 1]`

---

### `Crackle`

Deterministic chaos via the logistic map, iterated at `m_timing_rate`:

```
y[n+1] = k * y[n] * (1 - y[n])
```

Output is remapped from `(0, 1)` to `[-1, 1]` before amplitude scaling. Behaviour is entirely determined by `k` and the initial condition `y0`. Identical values always produce the same sequence.

```
k in [0,    1]   : converges to 0, silence
k in (1,    3]   : stable fixed point or period-2 orbit
k in (3,    3.57]: period-doubling cascade, rhythmic sub-harmonics
k in (3.57, 4]   : chaotic, dense broadband crackling
k = 4            : fully ergodic chaos, maximum spectral density
```

`k` is per-sample modulatable via an input node. The modulator output is added to the base `k` and the sum is clamped to `[0, 4]` before each iteration.

`set_k()` and `set_frequency()` are aliases, allowing `k` to be driven by any frequency-targeting generic code.

```cpp
// near-chaos default
auto crackle = std::make_shared<Crackle>(3.9, 0.5);

// modulate k with a slow LerpNoise to sweep through regimes
auto k_mod = std::make_shared<LerpNoise>(0.2F, LerpMode::LINEAR);
k_mod->set_amplitude(0.4); // modulation depth: k drifts +/- 0.4 around base
crackle->set_k_modulator(k_mod);

// period-doubling range with a non-default initial condition
auto rhythmic = std::make_shared<Crackle>(3.2, 0.3);
```

**Parameters**

- `k` - bifurcation parameter in `[0, 4]`, clamped on set
- `y0` - initial condition in `(0, 1)`, endpoints excluded; call `reset_state()` to return to it
- `amplitude` - output scaling

---

## CMake

`mf_sc_noise.cmake` defines the `mf_sc_noise` target and links `MayaFlux::MayaFluxLib`. In the consuming project's `community.cmake`:

```
mf_sc_noise
```

That is the only required change. `weave community add mf_sc_noise` acquires the module before building.

---

## Conventions this module demonstrates

- Inherit `MayaFlux::Nodes::Generator::Generator` directly for nodes with no reusable intermediate base.
- Use `MayaFlux::Nodes::Generator` as the namespace. No community-specific prefix.
- Use `Kinesis::Stochastic` for randomness, not `std::mt19937` directly. Seed control and algorithm switching come for free.
- Map semantically meaningful parameters onto existing `Generator` fields where natural (`m_frequency` for density in `Dust`, `m_frequency` aliased to `k` in `Crackle`). This keeps the node composable with generic frequency-modulating code.
- `save_state` / `restore_state` cover all fields that affect output: phase accumulators, interpolation state, map state. Modulator chains cascade recursively.
- No modulator inputs on `Dust` and `LerpNoise`; their primary parameters are scalars set at construction or via setters. `Crackle` has a k-modulator because per-sample k variation is the primary expressive control.
- `notify_tick` is called unconditionally at the end of `process_sample`, guarded only by `m_state_saved` and `m_networked_node`, matching the pattern in Sine and Impulse exactly.
