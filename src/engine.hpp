#pragma once
// Alles-in-einem-Header: ein #include "engine.hpp" statt jede Datei einzeln.
#include "core/mainloop.hpp"
#include "platform/window.hpp"
#include "platform/input.hpp"
#include "render/gpu.hpp"
#include "render/mesh.hpp"
#include "render/texture.hpp"
#include "render/camera.hpp"
#include "render/transform.hpp"
#include "render/object.hpp"
#include "render/shapes.hpp"
#include "render/draw2d.hpp"
#include "render/skinmesh.hpp"
#include "anim/skeleton.hpp"
#include "anim/animator.hpp"
#include "assets/model.hpp"
#include "assets/skinmodel.hpp"
#include "audio/sound.hpp"
#include "audio/audio.hpp"
#ifdef ENGINE_NET       // nur wenn die Engine mit Netzwerk gebaut wurde (-DENGINE_NET=ON)
#include "net/bytes.hpp"
#include "net/net.hpp"
#endif
