cmake_minimum_required(VERSION 3.24)
project(engine CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)   # exe, dll und Shader

# ---- Fertige Libraries (werden nur einmal gebaut) ----
include(FetchContent)
FetchContent_Declare(SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.4.22
    GIT_SHALLOW TRUE)
FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.3
    GIT_SHALLOW TRUE)
# stb_image: Bilder laden (nur Header, auf einen festen Stand gepinnt)
FetchContent_Declare(stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG 21866938dc8288aec83f31bb02e655a0d3847cd7)
# cgltf: glTF-Modelle (.glb/.gltf) lesen (nur Header, auf Release v1.15 gepinnt)
FetchContent_Declare(cgltf
    GIT_REPOSITORY https://github.com/jkuhlmann/cgltf.git
    GIT_TAG v1.15
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(SDL3 glm stb cgltf)

# ---- Deine Engine: eine Library ----
add_library(engine STATIC
    src/core/mainloop.cpp
    src/platform/window.cpp
    src/platform/input.cpp
    src/render/gpu.cpp
    src/render/mesh.cpp
    src/render/camera.cpp
    src/render/texture.cpp
    src/render/shapes.cpp
    src/render/draw2d.cpp
    src/assets/model.cpp
    src/audio/sound.cpp
    src/audio/audio.cpp
    src/audio/vorbis_impl.c)
target_include_directories(engine PUBLIC src)
target_include_directories(engine PRIVATE ${stb_SOURCE_DIR} ${cgltf_SOURCE_DIR})
target_link_libraries(engine PUBLIC SDL3::SDL3 glm::glm)
target_compile_definitions(engine PUBLIC GLM_FORCE_DEPTH_ZERO_TO_ONE)

# ---- Netzwerk (optional): ENet, UDP mit zuverlaessigen/unzuverlaessigen Paketen ----
# ausschalten mit: cmake -DENGINE_NET=OFF ...  (dann wird ENet nicht geladen)
option(ENGINE_NET "Netzwerk-Modul (ENet) in die Engine einbauen" ON)
if(ENGINE_NET)
    FetchContent_Declare(enet
        GIT_REPOSITORY https://github.com/lsalzman/enet.git
        GIT_TAG v1.3.18
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(enet)
    target_sources(engine PRIVATE src/net/net.cpp)
    # ENet setzt seinen Include-Ordner nur fuer sich selbst, deshalb hier von Hand (nur fuer net.cpp noetig)
    target_include_directories(engine PRIVATE ${enet_SOURCE_DIR}/include)
    target_link_libraries(engine PUBLIC enet)       # unter Windows bringt enet ws2_32 und winmm selbst mit
    target_compile_definitions(engine PUBLIC ENGINE_NET=1)
endif()

# ---- gamelib: Hilfs-Library fuers Spiel (GUI, spaeter Kollision). NICHT Teil der Engine. ----
add_library(gamelib STATIC gamelib/gui.cpp)
target_include_directories(gamelib PUBLIC ${CMAKE_SOURCE_DIR})     # #include "gamelib/gui.hpp"
target_link_libraries(gamelib PUBLIC engine)

# ---- Shader automatisch kompilieren ----
find_program(GLSLC glslc REQUIRED)
set(SPV_FILES)
foreach(SHADER basic.vert basic.frag ui.vert ui.frag)
    set(SPV ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${SHADER}.spv)
    add_custom_command(OUTPUT ${SPV}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
        COMMAND ${GLSLC} ${CMAKE_SOURCE_DIR}/shaders/${SHADER} -o ${SPV}
        DEPENDS ${CMAKE_SOURCE_DIR}/shaders/${SHADER})
    list(APPEND SPV_FILES ${SPV})
endforeach()
add_custom_target(shaders DEPENDS ${SPV_FILES})

# ---- Assets (Bilder usw.) neben die exe kopieren ----
add_custom_target(assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/assets)

# ---- Examples ----
add_executable(matrix examples/matrix.cpp)
target_link_libraries(matrix PRIVATE engine)
add_dependencies(matrix shaders)

add_executable(camdemo examples/camdemo.cpp)
target_link_libraries(camdemo PRIVATE engine)
add_dependencies(camdemo shaders assets)

add_executable(modeldemo examples/modeldemo.cpp)
target_link_libraries(modeldemo PRIVATE engine)
add_dependencies(modeldemo shaders assets)

add_executable(guidemo examples/guidemo.cpp)
target_link_libraries(guidemo PRIVATE gamelib)
add_dependencies(guidemo shaders assets)

add_executable(audiodemo examples/audiodemo.cpp)
target_link_libraries(audiodemo PRIVATE gamelib)
add_dependencies(audiodemo shaders assets)

if(ENGINE_NET)
    add_executable(netdemo examples/netdemo.cpp)
    target_link_libraries(netdemo PRIVATE gamelib)
    add_dependencies(netdemo shaders assets)
endif()

if(WIN32)   # SDL3.dll neben die exe (liegt fuer alle Examples im selben Ordner)
    add_custom_command(TARGET matrix POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:matrix>)
endif()
