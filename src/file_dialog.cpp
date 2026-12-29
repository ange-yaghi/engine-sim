#include "../include/file_dialog.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <commdlg.h>

#include <filesystem>

std::string openFileDialog(
    const std::string &title,
    const std::string &initialDirectory,
    const std::string &fileDescription,
    const std::string &extension)
{
    // Assets are located relative to the working directory, which the dialog
    // changes while the user navigates.
    std::error_code error;
    const std::filesystem::path workingDirectory = std::filesystem::current_path(error);
    const std::string directory =
        std::filesystem::absolute(initialDirectory, error)
            .lexically_normal().make_preferred().string();

    // Pairs of null-terminated strings
    std::string filter = fileDescription + " (*." + extension + ")";
    filter += '\0';
    filter += "*." + extension;
    filter += '\0';

    char path[4096] = "";

    OPENFILENAMEA parameters = {};
    parameters.lStructSize = sizeof(parameters);
    parameters.hwndOwner = GetActiveWindow();
    parameters.lpstrFilter = filter.c_str();
    parameters.lpstrFile = path;
    parameters.nMaxFile = sizeof(path);
    parameters.lpstrInitialDir = directory.c_str();
    parameters.lpstrTitle = title.c_str();
    parameters.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;

    const bool selected = GetOpenFileNameA(&parameters) != 0;
    std::filesystem::current_path(workingDirectory, error);

    return selected ? path : "";
}
