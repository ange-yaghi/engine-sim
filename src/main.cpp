#include "../include/engine_sim_application.h"

#include <iostream>

#if defined(__APPLE__)

#include <boost/filesystem.hpp>

namespace {
    // Assets and scripts are located relative to the working directory, which
    // is expected to be a direct subdirectory of the project.
    bool setWorkingDirectory() {
        namespace fs = boost::filesystem;

        const fs::path executablePath = dbasic::GetModulePath().ToString();
        const fs::path candidates[] = {
            fs::current_path(),
            executablePath,
            executablePath / "..",
            fs::path(ATG_ENGINE_SIM_PROJECT_DIR) / "assets"
        };

        for (const fs::path &path : candidates) {
            boost::system::error_code error;
            if (fs::exists(path / "../assets/main.mr", error)
                && fs::exists(path / "../es/engine_sim.mr", error))
            {
                fs::current_path(path, error);
                if (!error) return true;
            }
        }

        return false;
    }
}

int main(int, char **) {
    if (!setWorkingDirectory()) {
        std::cerr << "Could not find the assets directory\n";
        return 1;
    }

    EngineSimApplication application;
    application.initialize(nullptr, ysContextObject::DeviceAPI::OpenGL4_0);
    application.run();
    application.destroy();

    return 0;
}

#else

int WINAPI WinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPSTR lpCmdLine,
    _In_ int nCmdShow)
{
    (void)nCmdShow;
    (void)lpCmdLine;
    (void)hPrevInstance;

    EngineSimApplication application;
    application.initialize((void *)&hInstance, ysContextObject::DeviceAPI::DirectX11);
    application.run();
    application.destroy();

    return 0;
}

#endif /* __APPLE__ */
