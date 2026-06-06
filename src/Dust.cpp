#include "Dust.hpp"

namespace MayaFlux::Nodes::Generator {

Dust::~Dust() = default;

Dust::Dust(float density, DustPolarity polarity, double amplitude)
    : m_polarity(polarity)
{
    m_amplitude = amplitude;
    m_frequency = density;
    recompute_threshold();
}

void Dust::set_density(float density)
{
    m_frequency = density;
    recompute_threshold();
}

void Dust::set_polarity(DustPolarity polarity)
{
    m_polarity = polarity;
}

void Dust::set_frequency(float frequency)
{
    m_frequency = frequency;
    recompute_threshold();
}

void Dust::seed(uint64_t s)
{
    m_gate.seed(s);
    m_value.seed(s ^ 0xdeadbeefcafe0000ULL);
}

void Dust::recompute_threshold()
{
    const auto rate = static_cast<double>(m_timing_rate);
    m_threshold = (rate > 0.0)
        ? std::clamp(static_cast<double>(m_frequency) / rate, 0.0, 1.0)
        : 0.0;
}

double Dust::draw_amplitude()
{
    double u = m_value(0.0, 1.0);
    if (u == 0.0)
        u = std::numeric_limits<double>::min();

    if (m_polarity == DustPolarity::UNIPOLAR)
        return u;

    const double sign = (m_gate(0.0, 1.0) < 0.5) ? -1.0 : 1.0;
    return sign * u;
}

double Dust::process_sample(double /*input*/)
{
    const double u = m_gate(0.0, 1.0);
    const double out = (u < m_threshold)
        ? draw_amplitude() * m_amplitude
        : 0.0;

    m_last_output = out;

    if ((!m_state_saved || m_fire_events_during_snapshot) && !m_networked_node)
        notify_tick(out);

    return out;
}

std::vector<double> Dust::process_batch(unsigned int num_samples)
{
    std::vector<double> out(num_samples);
    for (unsigned int i = 0; i < num_samples; ++i)
        out[i] = process_sample(0.0);
    return out;
}

void Dust::save_state()
{
    m_saved_last_output = m_last_output;
    m_state_saved = true;
}

void Dust::restore_state()
{
    m_last_output = m_saved_last_output;
    m_state_saved = false;
}

} // namespace MayaFlux::Nodes::Generator
