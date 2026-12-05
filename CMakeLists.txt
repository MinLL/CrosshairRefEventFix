cmake_minimum_required(VERSION 3.25)

# Laid out after RadiantBow-Rebalance/native and example 03 of the SkyrimNet plugin examples
# (FatelessAI/SkyrimNet-ExamplePlugin): the same vcpkg port of CommonLibSSE-NG, triplet and presets.
# One DLL for Skyrim SE, AE and VR.
project(CrosshairRefEventFix VERSION 1.0.0 LANGUAGES C CXX)

find_package(directxtk CONFIG REQUIRED)  # CommonLibSSE's config expects it found first
find_package(CommonLibSSE CONFIG REQUIRED)

add_commonlibsse_plugin(CrosshairRefEventFix
    NAME "CrosshairRefEventFix"
    AUTHOR "MinLL"
    VERSION ${PROJECT_VERSION}
    USE_ADDRESS_LIBRARY
    SOURCES
        src/main.cpp)

target_compile_features(CrosshairRefEventFix PRIVATE cxx_std_23)
target_compile_definitions(CrosshairRefEventFix PRIVATE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
    PLUGIN_VERSION="${PROJECT_VERSION}")
target_compile_options(CrosshairRefEventFix PRIVATE /W4 /permissive- /utf-8)
target_include_directories(CrosshairRefEventFix PRIVATE src)
target_precompile_headers(CrosshairRefEventFix PRIVATE src/PCH.h)
target_link_libraries(CrosshairRefEventFix PRIVATE CommonLibSSE::CommonLibSSE)
