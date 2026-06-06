set(MF_MIN_VERSION "0.3.0")
set(MF_NEEDS_LILA OFF)

file(GLOB_RECURSE _mf_sc_noise_sources CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/community/mf_sc_noise/src/*.cpp"
)

add_library(mf_sc_noise OBJECT
    ${_mf_sc_noise_sources}
)

target_include_directories(mf_sc_noise PUBLIC
    "${CMAKE_SOURCE_DIR}/community/mf_sc_noise/src"
)

set_target_properties(mf_sc_noise PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
)

target_link_libraries(mf_sc_noise PUBLIC MayaFlux::MayaFluxLib)

if(MF_NEEDS_LILA)
    target_link_libraries(mf_sc_noise PUBLIC MayaFlux::MayaFluxHost)
endif()
