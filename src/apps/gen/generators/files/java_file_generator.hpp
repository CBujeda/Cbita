#ifndef CBITA_GEN_GENERATORS_FILES_JAVA_FILE_GENERATOR_HPP
#define CBITA_GEN_GENERATORS_FILES_JAVA_FILE_GENERATOR_HPP

#include <filesystem>

#include "core/fs_helper.hpp"

namespace gen::file_generator {

bool generateJava(const std::filesystem::path& targetPath,
                  const WriteOptions& opts = {},
                  bool callStarterApp = false);

} // namespace gen::file_generator

#endif // CBITA_GEN_GENERATORS_FILES_JAVA_FILE_GENERATOR_HPP
