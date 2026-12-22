cmake_minimum_required(VERSION 3.24)
project(engine CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Nur wenn die Engine das Hauptprojekt ist: Examples bauen und exe nach build/bin.
# Als Unterprojekt (FetchContent/add_subdirectory) bleibt beides aus und das Hauptprojekt bestimmt.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(ENGINE_IS_TOP ON)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)   # exe, dll und Shader
else()
    set(ENGINE_IS_TOP OFF)
endif()
option(ENGINE_BUILD_EXAMPLES "Examples mitbauen" ${ENGINE_IS_TOP})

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
    src/render/skinmesh.cpp
    src/anim/animator.cpp
    src/assets/model.cpp
    src/assets/skinmodel.cpp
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

# ---- Shader automatisch kompilieren (nach build/<engine>/shaders, immer, auch als Unterprojekt) ----
find_program(GLSLC glslc REQUIRED)
set(ENGINE_SHADER_DIR ${CMAKE_CURRENT_BINARY_DIR}/shaders)
set(SPV_FILES)
foreach(SHADER basic.vert basic.frag skin.vert ui.vert ui.frag)
    set(SPV ${ENGINE_SHADER_DIR}/${SHADER}.spv)
    add_custom_command(OUTPUT ${SPV}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${ENGINE_SHADER_DIR}
        COMMAND ${GLSLC} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${SHADER} -o ${SPV}
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${SHADER})
    list(APPEND SPV_FILES ${SPV})
endforeach()
add_custom_target(engine_shaders DEPENDS ${SPV_FILES})
set_property(GLOBAL PROPERTY ENGINE_SPV_FILES "${SPV_FILES}")   # die Funktion unten laeuft im Scope des Aufrufers

# ---- engine_setup(ziel): in jedes Programm einbauen, das die Engine nutzt ----
# Legt die kompilierten Shader (und unter Windows SDL3.dll) neben die exe von "ziel".
function(engine_setup target)
    get_property(spv GLOBAL PROPERTY ENGINE_SPV_FILES)
    add_dependencies(${target} engine_shaders)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${spv} $<TARGET_FILE_DIR:${target}>)
    if(WIN32)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:${target}>)
    endif()
endfunction()

# ---- Examples (nur wenn ENGINE_BUILD_EXAMPLES) ----
if(ENGINE_BUILD_EXAMPLES)
    # Assets der Examples neben die exe kopieren
    add_custom_target(assets ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/assets ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/assets)

    set(EXAMPLES matrix camdemo modeldemo skeldemo)
    foreach(E ${EXAMPLES})
        set(NAME ${E})
        add_executable(${NAME} examples/${NAME}.cpp)
        target_link_libraries(${NAME} PRIVATE engine)
        engine_setup(${NAME})
        add_dependencies(${NAME} assets)
    endforeach()

    # Test (braucht Fenster + GPU, wie die Examples): Skelett, Animator, SkinnedModel-Loader
    add_executable(anim_test tests/anim_test.cpp)
    target_link_libraries(anim_test PRIVATE engine)
    engine_setup(anim_test)
    add_dependencies(anim_test assets)
endif()
