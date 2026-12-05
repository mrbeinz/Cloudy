#include "camera.h"

namespace game {

Camera read_camera(const mem::Process& p, uintptr_t cam_inst, uintptr_t visual_engine) {
    Camera c{};
    if (cam_inst) {
        c.fov = p.read<float>(cam_inst + off::g_auto.camera_fov);
        p.read_raw(cam_inst + off::g_auto.camera_position_off, &c.pos, sizeof(Vec3));
    }
    if (visual_engine) {
        p.read_raw(visual_engine + off::g_auto.visual_view_matrix_off, c.view, sizeof(c.view));
    }
    return c;
}

bool world_to_screen(const Camera& cam, const Vec3& w,
                     float sw, float sh, float& ox, float& oy) {
    const float* m = cam.view;
    float cx = m[ 0]*w.x + m[ 1]*w.y + m[ 2]*w.z + m[ 3];
    float cy = m[ 4]*w.x + m[ 5]*w.y + m[ 6]*w.z + m[ 7];
    float cz = m[ 8]*w.x + m[ 9]*w.y + m[10]*w.z + m[11];
    float cw = m[12]*w.x + m[13]*w.y + m[14]*w.z + m[15];
    (void)cz;
    if (cw < 0.1f) return false;
    float ndc_x = cx / cw;
    float ndc_y = cy / cw;
    ox = (ndc_x * 0.5f + 0.5f) * sw;
    oy = (1.f - (ndc_y * 0.5f + 0.5f)) * sh;
    return true;
}

} // namespace game
