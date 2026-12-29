#ifndef ATG_ENGINE_SIM_FILE_DIALOG_H
#define ATG_ENGINE_SIM_FILE_DIALOG_H

#include <string>

// Shows the native dialog for opening a file and blocks until it's closed.
// The extension is specified without a dot. Returns an absolute path or an
// empty string if the user cancelled.
std::string openFileDialog(
    const std::string &title,
    const std::string &initialDirectory,
    const std::string &fileDescription,
    const std::string &extension);

#endif /* ATG_ENGINE_SIM_FILE_DIALOG_H */
