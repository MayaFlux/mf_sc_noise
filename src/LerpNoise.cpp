#include "LerpNoise.hpp"

namespace MayaFlux::Nodes::Generator {

LerpNoise::LerpNoise(float frequency, LerpMode mode, double amplitude)
    : m_mode(mode)
{
    m_amplitude = amplitude;
    m_frequency = frequency;
    recompute_interval();
    m_target = m_rng(-1.0, 1.0);
    m_current = m_rng(-1.0, 1.0);
}

LerpNoise::~LerpNoise() = default;

void LerpNoise::set_frequency(float frequency)
{
    m_frequency = frequency;
    recompute_interval();
}

void LerpNoise::set_mode(LerpMode mode)
{
    m_mode = mode;
}

void LerpNoise::seed(uint64_t s)
{
    m_rng.seed(s);
}

void LerpNoise::recompute_interval()
{
    const auto rate = static_cast<double>(m_timing_rate);
    const auto freq = static_cast<double>(m_frequency);
    m_interval = (freq > 0.0)
        ? std::max(1u, static_cast<uint32_t>(rate / freq))
        : 1u;
}

void LerpNoise::advance_target()
{
    m_current = m_target;
    m_target = m_rng(-1.0, 1.0);
    m_phase_count = 0;
}

double LerpNoise::interpolate(double t) const
{
    switch (m_mode) {
    case LerpMode::STEP:
        return m_target;

    case LerpMode::LINEAR:
        return std::lerp(m_current, m_target, t);

    case LerpMode::QUADRATIC: {
        const double s = t * t * (3.0 - 2.0 * t);
        return std::lerp(m_current, m_target, s);
    }
    }
    return m_target;
}

double LerpNoise::process_sample(double /*input*/)
{
    if (m_phase_count >= m_interval)
        advance_target();

    const double t = (m_interval > 1)
        ? static_cast<double>(m_phase_count) / static_cast<double>(m_interval - 1)
        : 1.0;

    const double out = interpolate(t) * m_amplitude;
    ++m_phase_count;
    m_last_output = out;

    if ((!m_state_saved || m_fire_events_during_snapshot) && !m_networked_node)
        notify_tick(out);

    return out;
}

std::vector<double> LerpNoise::process_batch(unsigned int num_samples)
{
    std::vector<double> out(num_samples);
    for (unsigned int i = 0; i < num_samples; ++i)
        out[i] = process_sample(0.0);
    return out;
}

void LerpNoise::save_state()
{
    m_saved_current = m_current;
    m_saved_target = m_target;
    m_saved_phase_count = m_phase_count;
    m_saved_last_output = m_last_output;
    m_state_saved = true;
}

void LerpNoise::restore_state()
{
    m_current = m_saved_current;
    m_target = m_saved_target;
    m_phase_count = m_saved_phase_count;
    m_last_output = m_saved_last_output;
    m_state_saved = false;
}

} // namespace MayaFlux::Nodes::Generator
