#include "Crackle.hpp"

#include <MayaFlux/Nodes/NodeUtils.hpp>

namespace MayaFlux::Nodes::Generator {

Crackle::Crackle(double k, double y0, double amplitude)
    : m_k(std::clamp(k, 0.0, 4.0))
    , m_y0(std::clamp(y0, std::numeric_limits<double>::min(), 1.0 - std::numeric_limits<double>::epsilon()))
    , m_y(m_y0)
{
    m_amplitude = amplitude;
    m_frequency = static_cast<float>(m_k);
}

Crackle::~Crackle() = default;

void Crackle::set_k(double k)
{
    m_k = std::clamp(k, 0.0, 4.0);
    m_frequency = static_cast<float>(m_k);
}

void Crackle::set_frequency(float frequency)
{
    set_k(static_cast<double>(frequency));
}

void Crackle::set_initial_condition(double y0)
{
    m_y0 = std::clamp(y0,
        std::numeric_limits<double>::min(),
        1.0 - std::numeric_limits<double>::epsilon());
    m_y = m_y0;
}

void Crackle::reset_state()
{
    m_y = m_y0;
}

void Crackle::set_k_modulator(const std::shared_ptr<Node>& modulator)
{
    m_k_modulator = modulator;
}

void Crackle::clear_k_modulator()
{
    m_k_modulator = nullptr;
}

double Crackle::process_sample(double /*input*/)
{
    double effective_k = m_k;

    if (m_k_modulator) {
        atomic_inc_modulator_count(m_k_modulator->m_modulator_count, 1);
        const uint32_t state = m_k_modulator->m_state.load();
        if (state & NodeState::PROCESSED) {
            effective_k += m_k_modulator->get_last_output();
        } else {
            effective_k += m_k_modulator->process_sample(0.0);
            atomic_add_flag(m_k_modulator->m_state, NodeState::PROCESSED);
        }
        effective_k = std::clamp(effective_k, 0.0, 4.0);
    }

    m_y = effective_k * m_y * (1.0 - m_y);

    // Guard against collapse to 0 or 1 from floating-point error at extremes
    if (m_y <= 0.0 || m_y >= 1.0)
        m_y = m_y0;

    const double out = (m_y * 2.0 - 1.0) * m_amplitude;
    m_last_output = out;

    if ((!m_state_saved || m_fire_events_during_snapshot) && !m_networked_node)
        notify_tick(out);

    if (m_k_modulator) {
        atomic_dec_modulator_count(m_k_modulator->m_modulator_count, 1);
        try_reset_processed_state(m_k_modulator);
    }

    return out;
}

std::vector<double> Crackle::process_batch(unsigned int num_samples)
{
    std::vector<double> out(num_samples);
    for (unsigned int i = 0; i < num_samples; ++i)
        out[i] = process_sample(0.0);
    return out;
}

void Crackle::save_state()
{
    m_saved_y = m_y;
    m_saved_last_output = m_last_output;
    if (m_k_modulator)
        m_k_modulator->save_state();
    m_state_saved = true;
}

void Crackle::restore_state()
{
    m_y = m_saved_y;
    m_last_output = m_saved_last_output;
    if (m_k_modulator)
        m_k_modulator->restore_state();
    m_state_saved = false;
}

std::vector<std::pair<ModulatorRole, std::shared_ptr<Node>>>
Crackle::get_modulators() const
{
    if (m_k_modulator)
        return { { ModulatorRole::SignalMod, m_k_modulator } };
    return { };
}

} // namespace MayaFlux::Nodes::Generator
