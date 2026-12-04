#ifndef CBITA_GEN_GENERATORS_FILES_FILE_GENERATOR_HPP
#define CBITA_GEN_GENERATORS_FILES_FILE_GENERATOR_HPP

#include <filesystem>
#include <string_view>

#include "core/fs_helper.hpp"
#include "generators/files/cpp_file_generator.hpp"
#include "generators/files/java_file_generator.hpp"
#include "generators/files/misc_file_generator.hpp"
#include "generators/files/template_writer.hpp"
#include "generators/files/web_file_generator.hpp"

namespace gen::file_generator {

bool canGenerateByFilename(std::string_view fileName);
bool generateByFilename(const std::filesystem::path& targetPath,
                        const WriteOptions& opts = {});

} // namespace gen::file_generator

#endif // CBITA_GEN_GENERATORS_FILES_FILE_GENERATOR_HPP
