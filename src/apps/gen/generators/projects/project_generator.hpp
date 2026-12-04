#ifndef CBITA_GEN_GENERATORS_PROJECTS_PROJECT_GENERATOR_HPP
#define CBITA_GEN_GENERATORS_PROJECTS_PROJECT_GENERATOR_HPP

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "core/fs_helper.hpp"

namespace gen::project_generator {

struct ProjectTypeInfo {
    std::string id;
    std::string description;
};

const std::vector<ProjectTypeInfo>& availableProjectTypes();

bool generateProject(std::string_view type,
                     const std::filesystem::path& rootDir,
                     std::string_view explicitName = "",
                     const WriteOptions& opts = {});

} // namespace gen::project_generator

#endif // CBITA_GEN_GENERATORS_PROJECTS_PROJECT_GENERATOR_HPP
