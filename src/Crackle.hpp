#pragma once

#include <MayaFlux/Nodes/Generators/Generator.hpp>

namespace MayaFlux::Nodes::Generator {

/**
 * @class Crackle
 * @brief Deterministic chaos generator via the logistic map.
 *
 * Iterates the logistic map at audio rate:
 *
 *   y[n+1] = k * y[n] * (1 - y[n])
 *
 * The map is defined on (0, 1). Output is remapped to [-1, 1] before
 * amplitude scaling. Behaviour is entirely determined by the bifurcation
 * parameter k and the initial condition y0:
 *
 *   k in [0,   1]  : converges to 0, silence
 *   k in (1,   3]  : stable fixed point or period-2 orbit, sparse clicks
 *   k in (3,   3.57]: period-doubling cascade, rhythmic sub-harmonics
 *   k in (3.57, 4] : chaotic, dense broadband crackling
 *   k = 4          : fully ergodic chaos, maximum spectral density
 *
 * Unlike stochastic generators, identical k and y0 always produce the
 * same sequence. This makes Crackle deterministically seedable while
 * remaining perceptually noisy at high k.
 *
 * k is modulatable per sample via an input node. The modulator output is
 * added to the base k and the result is clamped to [0, 4] before each
 * iteration. Setting k via set_k() or set_frequency() are aliases.
 */
class Crackle : public Generator {
public:
    /**
     * @brief Construct a Crackle generator.
     * @param k         Bifurcation parameter in [0, 4]. Default 3.9 (near-chaos).
     * @param y0        Initial condition in (0, 1). Default 0.5.
     * @param amplitude Output amplitude scaling.
     */
    explicit Crackle(double k = 3.9, double y0 = 0.5, double amplitude = 1.0);

    ~Crackle() override;

    /**
     * @brief Advance the logistic map by one sample.
     * @param input Unused; present for node graph compatibility.
     * @return Current map value remapped to [-1, 1] and scaled by amplitude.
     */
    double process_sample(double input = 0.0) override;

    /**
     * @brief Advance the logistic map for a block of samples.
     * @param num_samples Number of samples to generate.
     * @return Vector of length num_samples.
     */
    std::vector<double> process_batch(unsigned int num_samples) override;

    /**
     * @brief Set the bifurcation parameter.
     * @param k Clamped to [0, 4].
     */
    void set_k(double k);

    /**
     * @brief Set the initial condition and reset the map state.
     * @param y0 Clamped to (0, 1) — endpoints are excluded as they
     *           collapse the map to the fixed point 0.
     */
    void set_initial_condition(double y0);

    /**
     * @brief Reset the map state to the stored initial condition.
     */
    void reset_state();

    /**
     * @brief Connect a node to modulate k per sample.
     * @param modulator Node whose output is added to the base k each sample.
     */
    void set_k_modulator(const std::shared_ptr<Node>& modulator);

    /**
     * @brief Disconnect the k modulator.
     */
    void clear_k_modulator();

    /**
     * @brief Alias for set_k(); allows use with generic frequency-targeting code.
     * @param frequency Interpreted as k, clamped to [0, 4].
     */
    void set_frequency(float frequency) override;

    [[nodiscard]] double get_k() const { return m_k; }
    [[nodiscard]] double get_y() const { return m_y; }

    void save_state() override;
    void restore_state() override;

    [[nodiscard]] std::vector<std::pair<ModulatorRole, std::shared_ptr<Node>>>
    get_modulators() const override;

private:
    double m_k;
    double m_y0;
    double m_y;

    std::shared_ptr<Node> m_k_modulator;

    double m_saved_y { 0.0 };
    double m_saved_last_output { 0.0 };
};

} // namespace MayaFlux::Nodes::Generator
