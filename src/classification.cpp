//
// Created by dmytro on 15.12.2026.
//

#include <syncie/data/classification.hpp>

#include <algorithm>
#include <array>
#include <ranges>
#include <string_view>

#include <boost/algorithm/string/case_conv.hpp>

namespace fs = std::filesystem;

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

static constexpr uint32_t KB = 1024;
static constexpr uint32_t MB = KB * 1024;

static constexpr uint32_t insignificant_threshold = 8 * KB;
static constexpr uint32_t micro_threshold         = 512 * KB;
static constexpr uint32_t tiny_threshold          = 4 * MB;
static constexpr uint32_t small_threshold         = 16 * MB;
static constexpr uint32_t medium_threshold        = 48 * MB;
static constexpr uint32_t big_threshold           = 96 * MB;
static constexpr uint32_t large_threshold         = 256 * MB;

// It might seem like it's a fancy *entropy* algorithm, but no, at least not for now :D
ByteOrderPattern
analyze_byte_order_pattern(const fs::path& absolute_file_path) {
    auto extension = absolute_file_path.extension().string();
    boost::algorithm::to_lower(extension);

    if (std::ranges::contains(biased_pattern_file_extensions, extension)) {
        return ByteOrderPattern::predictable;
    }

    return ByteOrderPattern::unpredictable;
}

FileSizeTier
classify_file_size(const uintmax_t file_size) noexcept {
    if (file_size <= insignificant_threshold) {
        return FileSizeTier::Insignificant;
    }
    if (file_size <= micro_threshold) {
        return FileSizeTier::Micro;
    }
    if (file_size <= tiny_threshold) {
        return FileSizeTier::Tiny;
    }
    if (file_size <= small_threshold) {
        return FileSizeTier::Small;
    }
    if (file_size <= medium_threshold) {
        return FileSizeTier::Medium;
    }
    if (file_size <= big_threshold) {
        return FileSizeTier::Big;
    }
    if (file_size <= large_threshold) {
        return FileSizeTier::Large;
    }

    return FileSizeTier::Gigantic;
}

}
