#ifndef CBITA_GEN_GENERATORS_PROJECTS_PYTHON_PROJECT_HPP
#define CBITA_GEN_GENERATORS_PROJECTS_PYTHON_PROJECT_HPP

#include <filesystem>
#include <string_view>

#include "core/fs_helper.hpp"

namespace gen::project_generator {

bool scaffoldPythonProject(const std::filesystem::path& root,
                           std::string_view projectName,
                           const WriteOptions& opts);

} // namespace gen::project_generator

#endif // CBITA_GEN_GENERATORS_PROJECTS_PYTHON_PROJECT_HPP
