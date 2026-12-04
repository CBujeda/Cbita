#ifndef CBITA_GEN_GENERATORS_FILES_MISC_FILE_GENERATOR_HPP
#define CBITA_GEN_GENERATORS_FILES_MISC_FILE_GENERATOR_HPP

#include <filesystem>
#include <string_view>

#include "core/fs_helper.hpp"

namespace gen::file_generator {

bool generatePython(const std::filesystem::path& targetPath,
                    const WriteOptions& opts = {});

bool generateShell(const std::filesystem::path& targetPath,
                   const WriteOptions& opts = {});

bool generateMarkdown(const std::filesystem::path& targetPath,
                      const WriteOptions& opts = {},
                      std::string_view title = "");

bool generateGitignore(const std::filesystem::path& dirPath,
                       std::string_view projectType = "cpp",
                       const WriteOptions& opts = {});

bool generateMakefile(const std::filesystem::path& dirPath,
                      std::string_view projectType = "cpp",
                      std::string_view projectName = "",
                      const WriteOptions& opts = {});

} // namespace gen::file_generator

#endif // CBITA_GEN_GENERATORS_FILES_MISC_FILE_GENERATOR_HPP
