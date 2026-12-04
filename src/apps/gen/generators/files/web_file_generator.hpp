#ifndef CBITA_GEN_GENERATORS_FILES_WEB_FILE_GENERATOR_HPP
#define CBITA_GEN_GENERATORS_FILES_WEB_FILE_GENERATOR_HPP

#include <filesystem>
#include <string_view>

#include "core/fs_helper.hpp"

namespace gen::file_generator {

bool generateHtml(const std::filesystem::path& targetPath,
                  const WriteOptions& opts = {},
                  std::string_view title = "",
                  bool linkProjectAssets = false);

bool generateCss(const std::filesystem::path& targetPath,
                 const WriteOptions& opts = {});

bool generateJs(const std::filesystem::path& targetPath,
                const WriteOptions& opts = {});

} // namespace gen::file_generator

#endif // CBITA_GEN_GENERATORS_FILES_WEB_FILE_GENERATOR_HPP
