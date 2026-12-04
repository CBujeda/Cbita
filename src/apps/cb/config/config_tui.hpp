#ifndef CBITA_CB_CONFIG_CONFIG_TUI_HPP
#define CBITA_CB_CONFIG_CONFIG_TUI_HPP

#include <filesystem>

namespace cb::config {

int runConfigTui(const std::filesystem::path& homeDir,
                 const std::filesystem::path& binDir);

} // namespace cb::config

#endif // CBITA_CB_CONFIG_CONFIG_TUI_HPP
