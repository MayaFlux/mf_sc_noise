#pragma once

#include <MayaFlux/Kinesis/Stochastic/Stochastic.hpp>
#include <MayaFlux/Nodes/Generators/Generator.hpp>

namespace MayaFlux::Nodes::Generator {

/**
 * @enum DustPolarity
 * @brief Controls the amplitude polarity of fired impulses.
 */
enum class DustPolarity : uint8_t {
    UNIPOLAR, ///< Impulse amplitudes drawn from (0, 1]
    BIPOLAR, ///< Impulse amplitudes drawn from [-1, 1] \ {0}
};

/**
 * @class Dust
 * @brief Poisson point process generator producing sparse random impulses.
 *
 * Models a Poisson point process sampled at the node's timing rate.
 * On each sample the probability of a non-zero output is:
 *
 *   p = density / timing_rate
 *
 * When a hit occurs the output is a uniform random value whose sign is
 * controlled by DustPolarity. All other samples produce exactly 0.0.
 *
 * The density parameter maps onto m_frequency (Hz); set_frequency() and
 * set_density() are aliases, making Dust composable with any node that
 * drives a frequency input.
 *
 * Distinct from Random: Random produces a non-zero value on every sample
 * from a distribution. Dust produces zero almost always; the non-zero
 * value's magnitude is secondary to the temporal sparsity.
 */
class Dust : public Generator {
public:
    /**
     * @brief Construct a Dust generator.
     * @param density   Average number of impulses per second.
     * @param polarity  Unipolar (0,1] or bipolar [-1,1] impulse amplitudes.
     * @param amplitude Peak scaling applied after polarity mapping.
     */
    explicit Dust(
        float density = 100.0F,
        DustPolarity polarity = DustPolarity::UNIPOLAR,
        double amplitude = 1.0);

    ~Dust() override;

    /**
     * @brief Generate one sample of the Poisson impulse stream.
     * @param input Unused; present for node graph compatibility.
     * @return Scaled random amplitude on a hit, 0.0 otherwise.
     */
    double process_sample(double input = 0.0) override;

    /**
     * @brief Generate a block of Poisson impulse samples.
     * @param num_samples Number of samples to generate.
     * @return Vector of length num_samples.
     */
    std::vector<double> process_batch(unsigned int num_samples) override;

    /**
     * @brief Set the average impulse density.
     * @param density Impulses per second. Clamped to [0, timing_rate].
     *
     * Alias for set_frequency(); both update m_frequency and recompute
     * the per-sample threshold.
     */
    void set_density(float density);

    /**
     * @brief Set the impulse polarity.
     * @param polarity UNIPOLAR or BIPOLAR.
     */
    void set_polarity(DustPolarity polarity);

    /**
     * @brief Return the current density in impulses per second.
     */
    [[nodiscard]] float get_density() const { return m_frequency; }

    /**
     * @brief Return the current polarity.
     */
    [[nodiscard]] DustPolarity get_polarity() const { return m_polarity; }

    /**
     * @brief Override set_frequency to keep density and threshold in sync.
     * @param frequency New density in Hz.
     */
    void set_frequency(float frequency) override;

    /**
     * @brief Seed the internal Stochastic engine for deterministic output.
     * @param seed Seed value.
     */
    void seed(uint64_t seed);

    void save_state() override;
    void restore_state() override;

    [[nodiscard]] std::vector<std::pair<ModulatorRole, std::shared_ptr<Node>>>
    get_modulators() const override { return { }; }

private:
    DustPolarity m_polarity;

    Kinesis::Stochastic::Stochastic m_gate { Kinesis::Stochastic::Algorithm::UNIFORM };
    Kinesis::Stochastic::Stochastic m_value { Kinesis::Stochastic::Algorithm::UNIFORM };

    double m_threshold { 0.0 };
    double m_saved_last_output { 0.0 };

    /**
     * @brief Recompute the per-sample hit probability from m_frequency and m_timing_rate.
     */
    void recompute_threshold();

    /**
     * @brief Draw one impulse amplitude according to current polarity.
     * @return Value in (0,1] for UNIPOLAR, non-zero value in [-1,1] for BIPOLAR.
     */
    [[nodiscard]] double draw_amplitude();
};

} // namespace MayaFlux::Nodes::Generator
