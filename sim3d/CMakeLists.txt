cmake_minimum_required(VERSION 4.3.1)


# ==============================================================================
# 2. GLOBAL C++23 & MODULES CONFIGURATION
# ==============================================================================
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)

# ==============================================================================
# 3. PROJECT DECLARATION
# ==============================================================================
project(BlackHole LANGUAGES CXX)


# ==============================================================================
# 4. DEPENDENCIES
# ==============================================================================
find_package(Vulkan REQUIRED)
find_package(SDL3 REQUIRED)
find_package(slang REQUIRED)
find_package(ZLIB REQUIRED)

# ==============================================================================
# 5. TARGET DEFINITION
# ==============================================================================
add_executable(BlackHole
        src/main.cpp)

target_sources(BlackHole
        PRIVATE
        src/main.cpp

)
target_sources(BlackHole
        PUBLIC
        src/vma_impl.cpp
        src/tinyexrimpl.cpp
)
target_sources(BlackHole
        PUBLIC
        FILE_SET CXX_MODULES TYPE CXX_MODULES
        FILES
        src/vulkan/helpers.cppm
        src/vulkan/shader.cppm
        src/vulkan/context.cppm
        src/vulkan/ressources.cppm
        src/vulkan/common.cppm
        src/vulkan/init.cppm
        src/vulkan/utils.cppm
        src/engine.cppm
)

include(FetchContent)
FetchContent_Declare(
        tinyexr
        GIT_REPOSITORY https://github.com/syoyo/tinyexr.git
        GIT_TAG v1.0.9 # Utiliser un tag fixe est plus sûr que "master"
)
FetchContent_MakeAvailable(tinyexr)

include(FetchContent)
target_include_directories(${PROJECT_NAME} PRIVATE ${tinyexr_SOURCE_DIR})


target_link_libraries(BlackHole PRIVATE
        Vulkan::Vulkan
        SDL3::SDL3
        slang::slang
        ZLIB::ZLIB
)

target_compile_features(BlackHole PRIVATE cxx_std_23)

target_compile_options(BlackHole PRIVATE -Wall -Wextra -Wswitch-enum -fno-strict-aliasing -stdlib=libc++)
target_link_options(BlackHole PRIVATE -stdlib=libc++)
