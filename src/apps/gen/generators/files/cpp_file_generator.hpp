#ifndef CBITA_GEN_GENERATORS_FILES_CPP_FILE_GENERATOR_HPP
#define CBITA_GEN_GENERATORS_FILES_CPP_FILE_GENERATOR_HPP

#include <filesystem>
#include <string_view>

#include "core/fs_helper.hpp"

namespace gen::file_generator {

bool generateCpp(const std::filesystem::path& targetPath,
                 const WriteOptions& opts = {},
                 std::string_view headerInclude = "",
                 std::string_view projectName = "");

bool generateHpp(const std::filesystem::path& targetPath,
                 const WriteOptions& opts = {});

bool generateCppClass(const std::filesystem::path& basePath,
                      const WriteOptions& opts = {});

bool generateC(const std::filesystem::path& targetPath,
               const WriteOptions& opts = {},
               std::string_view headerInclude = "",
               std::string_view projectName = "");

bool generateH(const std::filesystem::path& targetPath,
               const WriteOptions& opts = {});

} // namespace gen::file_generator

#endif // CBITA_GEN_GENERATORS_FILES_CPP_FILE_GENERATOR_HPP
