//
// Created by dmytro on 15.12.2026.
//

#include <syncie/data/classification.hpp>

#include <algorithm>
#include <array>
#include <ranges>
#include <string_view>

#include <boost/algorithm/string/case_conv.hpp>

namespace syncie::data {

constexpr std::array biased_pattern_file_extensions = std::to_array<std::string_view>({
    // Plain text & documentation
    ".txt", ".md", ".rst", ".adoc", ".rtf", ".tex", ".log", ".csv", ".tsv",
    // Source code & scripts
    ".c", ".h", ".cpp", ".hpp", ".cc", ".hh", ".rs", ".go", ".py", ".js", ".ts",
    ".jsx", ".tsx", ".java", ".kt", ".cs", ".swift", ".rb", ".php", ".sh", ".bash",
    ".zsh", ".ps1", ".sql", ".lua", ".pl",
    // Web & markup
    ".html", ".htm", ".css", ".scss", ".less", ".xml", ".svg", ".xhtml",
    // Config & data serialization
    ".json", ".jsonl", ".ndjson", ".yaml", ".yml", ".toml", ".ini", ".cfg",
    ".conf", ".env", ".properties", ".proto", ".graphql",
    // Uncompressed archives & disk images
    ".tar", ".cpio", ".iso", ".img", ".raw", ".vmdk", ".vdi", ".qcow2", ".vhd", ".vhdx",
    // Uncompressed media
    ".bmp", ".tga", ".ppm", ".pgm", ".pbm", ".wav", ".aiff", ".pcm", ".yuv",
    // Databases & build artifacts
    ".db", ".sqlite", ".sqlite3", ".mdb", ".o", ".obj", ".a", ".lib", ".so",
    ".dll", ".exe", ".elf", ".wasm",
});

ByteOrderPattern analyze_byte_order_pattern(const std::filesystem::path& absolute_file_path) {
    auto extension = absolute_file_path.extension().string();
    boost::algorithm::to_lower(extension);

    if (std::ranges::contains(biased_pattern_file_extensions, extension)) {
        return ByteOrderPattern::predictable;
    }

    return ByteOrderPattern::unpredictable;
}

}
