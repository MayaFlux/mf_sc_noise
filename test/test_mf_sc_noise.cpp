#define MAYASIMPLE
#include "MayaFlux/MayaFlux.hpp"

#include "Crackle.hpp"
#include "Dust.hpp"

int main()
{
    MayaFlux::Init();

    MayaFlux::Start();

    auto dust = std::make_shared<Dust>(100.0F, DustPolarity::BIPOLAR, 1.0) | Audio[0];

    auto crackle = std::make_shared<Crackle>(3.9, 0.5, 1.0) | Audio[1];

    MayaFlux::Await();

    MayaFlux::End();

    return 0; // Test passed
}
