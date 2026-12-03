#pragma once
#include "entity.h"

namespace game {

struct Camera {
    float view[16]{};  // row-major from VisualEngine
    float fov = 70.f;
    Vec3  pos{};
};

Camera read_camera(const mem::Process& p,
                   uintptr_t camera_inst,
                   uintptr_t visual_engine);

// Project a world position to screen coords. Returns false if behind camera.
bool world_to_screen(const Camera& cam,
                     const Vec3& world,
                     float screen_w, float screen_h,
                     float& out_x, float& out_y);

} // namespace game
