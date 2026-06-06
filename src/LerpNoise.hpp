#pragma once

#include <MayaFlux/Kinesis/Stochastic.hpp>
#include <MayaFlux/Nodes/Generators/Generator.hpp>

namespace MayaFlux::Nodes::Generator {

/**
 * @enum LerpMode
 * @brief Interpolation mode between successive random target values.
 */
enum class LerpMode : uint8_t {
    STEP, ///< Hold value until next target, then jump (LFNoise0 equivalent)
    LINEAR, ///< Linear interpolation between current and next target (LFNoise1)
    QUADRATIC, ///< Quadratic (smoothstep) interpolation between targets (LFNoise2)
};

/**
 * @class LerpNoise
 * @brief Sub-audio-rate random value generator with interpolation.
 *
 * Draws a new random target value from a uniform distribution at a rate
 * controlled by m_frequency (in Hz). Between targets the output is
 * interpolated according to LerpMode. At audio rate this produces slowly
 * wandering signals useful for parameter modulation, LFO replacement, or
 * texture generation.
 *
 * Unlike Random, which fires a new value every sample, LerpNoise fires at
 * a sub-audio rate. Unlike Brownian motion in Stochastic, the target values
 * are independent draws rather than accumulated steps, giving bounded output
 * with no drift.
 *
 * Output is always in [-1, 1] before amplitude scaling. The random range
 * passed to Stochastic is [-1, 1], consistent with other generators in this
 * module.
 *
 * STEP mode: output equals the current target for the full interval, then
 * snaps to the next draw.
 *
 * LINEAR mode: output moves linearly from the previous target to the current
 * target over the interval duration.
 *
 * QUADRATIC mode: output follows a smoothstep curve (3t^2 - 2t^3) between
 * targets, producing a continuous first derivative at boundaries.
 */
class LerpNoise : public Generator {
public:
    /**
     * @brief Construct a LerpNoise generator.
     * @param frequency Rate at which new targets are drawn, in Hz.
     * @param mode      Interpolation mode between targets.
     * @param amplitude Output amplitude scaling.
     */
    explicit LerpNoise(
        float frequency = 10.0F,
        LerpMode mode = LerpMode::LINEAR,
        double amplitude = 1.0);

    ~LerpNoise() override;

    /**
     * @brief Advance the generator by one sample.
     * @param input Unused; present for node graph compatibility.
     * @return Interpolated output scaled by amplitude.
     */
    double process_sample(double input = 0.0) override;

    /**
     * @brief Advance the generator for a block of samples.
     * @param num_samples Number of samples to generate.
     * @return Vector of length num_samples.
     */
    std::vector<double> process_batch(unsigned int num_samples) override;

    /**
     * @brief Set the target draw rate.
     * @param frequency Hz. Recomputes the samples-per-interval counter.
     */
    void set_frequency(float frequency) override;

    /**
     * @brief Set the interpolation mode.
     * @param mode New LerpMode; takes effect at the next target draw.
     */
    void set_mode(LerpMode mode);

    /**
     * @brief Seed the internal Stochastic engine for deterministic output.
     * @param seed Seed value.
     */
    void seed(uint64_t seed);

    [[nodiscard]] LerpMode get_mode() const { return m_mode; }

    void save_state() override;
    void restore_state() override;

    [[nodiscard]] std::vector<std::pair<ModulatorRole, std::shared_ptr<Node>>>
    get_modulators() const override { return { }; }

private:
    LerpMode m_mode;

    Kinesis::Stochastic::Stochastic m_rng { Kinesis::Stochastic::Algorithm::UNIFORM };

    double m_current { 0.0 }; ///< Previous target (interpolation start)
    double m_target { 0.0 }; ///< Current target (interpolation end)

    uint32_t m_interval { 1 }; ///< Samples per target interval
    uint32_t m_phase_count { 0 }; ///< Samples elapsed in current interval

    double m_saved_current { 0.0 };
    double m_saved_target { 0.0 };
    uint32_t m_saved_phase_count { 0 };
    double m_saved_last_output { 0.0 };

    /**
     * @brief Recompute m_interval from m_frequency and m_timing_rate.
     */
    void recompute_interval();

    /**
     * @brief Draw the next target and advance current.
     */
    void advance_target();

    /**
     * @brief Evaluate the interpolation at normalized phase t in [0, 1].
     * @param t Normalized position within the current interval.
     * @return Interpolated value in [-1, 1].
     */
    [[nodiscard]] double interpolate(double t) const;
};

} // namespace MayaFlux::Nodes::Generator
