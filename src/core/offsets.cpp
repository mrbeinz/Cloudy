#include "offsets.h"

namespace off {

bool resolve(mem::Process& p, Resolved& out) {
    uintptr_t base = p.module_base(L"RobloxPlayerBeta.exe");
    if (!base) return false;

    out.task_scheduler = p.read<uintptr_t>(base + rva::task_scheduler);
    out.visual_engine  = p.read<uintptr_t>(base + rva::visual_engine);
    out.fake_dm        = p.read<uintptr_t>(base + rva::fake_dm);

    if (out.fake_dm)
        out.data_model = p.read<uintptr_t>(out.fake_dm + fake_dm::real_dm);

    if (out.data_model) {
        out.workspace = p.read<uintptr_t>(out.data_model + data_model::workspace);
        if (out.workspace)
            out.camera = p.read<uintptr_t>(out.workspace + workspace::current_camera);
    }
    return out.data_model != 0;
}

} // namespace off
