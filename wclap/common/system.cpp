// Rack's src/system.cpp for WebAssembly (module and editor): the same functions on std::filesystem, archives with zstd
// and a small tar reader and writer instead of libarchive, nothing that starts processes.
#include <common.hpp>
#include <string.hpp>
#include <system.hpp>

#include <zstd.h>

#include <algorithm>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <thread>

#ifdef __EMSCRIPTEN__
 #include <emscripten/emscripten.h>
#endif

namespace rack::system
{
namespace fs = std::filesystem;

template <typename Result, typename Function>
static Result attempt(Result fallback, Function f)
{
    try { return f(); }
    catch (const fs::filesystem_error&) { return fallback; }
}

template <typename Function>
static std::string attemptPath(Function f)
{
    return attempt(std::string(), [&] { return std::string(fs::path(f()).generic_string()); });
}

std::string join(const std::string& path1, const std::string& path2) { return (fs::path(path1) / fs::path(path2)).generic_string(); }

static void appendEntries(std::vector<std::string>& entries, const fs::path& dir, int depth)
{
    std::error_code error;
    for (const auto& entry : fs::directory_iterator(dir, error))
    {
        entries.push_back(entry.path().generic_string());
        if (depth != 0 && entry.is_directory(error))
            appendEntries(entries, entry.path(), depth - 1);
    }
}

std::vector<std::string> getEntries(const std::string& dirPath, int depth)
{
    std::vector<std::string> entries;
    appendEntries(entries, dirPath, depth);
    return entries;
}

bool exists(const std::string& path) { return attempt(false, [&] { return fs::exists(path); }); }
bool isFile(const std::string& path) { return attempt(false, [&] { return fs::is_regular_file(path); }); }
bool isDirectory(const std::string& path) { return attempt(false, [&] { return fs::is_directory(path); }); }
uint64_t getFileSize(const std::string& path) { return attempt(uint64_t(0), [&] { return uint64_t(fs::file_size(path)); }); }
bool rename(const std::string& from, const std::string& to) { return attempt(false, [&] { fs::rename(from, to); return true; }); }
bool createDirectory(const std::string& path) { return attempt(false, [&] { return fs::create_directory(path); }); }
bool createDirectories(const std::string& path) { return attempt(false, [&] { return fs::create_directories(path); }); }
bool createSymbolicLink(const std::string& target, const std::string& link) { return attempt(false, [&] { fs::create_symlink(target, link); return true; }); }
bool remove(const std::string& path) { return attempt(false, [&] { return fs::remove(path); }); }
int removeRecursively(const std::string& path) { return attempt(0, [&] { return int(fs::remove_all(path)); }); }
std::string getWorkingDirectory() { return "/"; }
void setWorkingDirectory(const std::string&) {}
std::string getTempDirectory() { return "/tmp"; }
std::string getAbsolute(const std::string& path) { return attemptPath([&] { return fs::absolute(path); }); }
std::string getCanonical(const std::string& path) { return attemptPath([&] { return fs::weakly_canonical(path); }); }
std::string getDirectory(const std::string& path) { return fs::path(path).parent_path().generic_string(); }
std::string getFilename(const std::string& path) { return fs::path(path).filename().generic_string(); }
std::string getStem(const std::string& path) { return fs::path(path).stem().generic_string(); }
std::string getExtension(const std::string& path) { return fs::path(path).extension().generic_string(); }

bool copy(const std::string& from, const std::string& to)
{
    return attempt(false, [&] { fs::copy(from, to, fs::copy_options::recursive | fs::copy_options::overwrite_existing); return true; });
}

std::vector<uint8_t> readFile(const std::string& path)
{
    FILE* const f = std::fopen(path.c_str(), "rb");
    if (!f)
        throw Exception("Cannot read file %s", path.c_str());
    DEFER({ std::fclose(f); });
    std::fseek(f, 0, SEEK_END);
    std::vector<uint8_t> data(size_t(std::max(0L, std::ftell(f))));
    std::fseek(f, 0, SEEK_SET);
    data.resize(std::fread(data.data(), 1, data.size(), f));
    return data;
}

uint8_t* readFile(const std::string& path, size_t* size)
{
    const auto data = readFile(path);
    auto* const copy = static_cast<uint8_t*>(std::malloc(std::max(size_t(1), data.size())));
    std::memcpy(copy, data.data(), data.size());
    if (size)
        *size = data.size();
    return copy;
}

void writeFile(const std::string& path, const std::vector<uint8_t>& data)
{
    FILE* const f = std::fopen(path.c_str(), "wb");
    if (!f)
        throw Exception("Cannot create file %s", path.c_str());
    std::fwrite(data.data(), 1, data.size(), f);
    std::fclose(f);
}

// ---------------------------------------------------------------------------------------------------------------------
// .vcv files: tar + zstd, as Rack writes and reads them. No times or owners: the same patch gives the same bytes.

static constexpr size_t tarBlock = 512;

static void addTarHeader(std::vector<uint8_t>& tar, const std::string& name, size_t size, char type)
{
    if (name.size() > 99)
        throw Exception("Path is too long for a patch file: %s", name.c_str());
    char header[tarBlock] = {};
    std::strcpy(header, name.c_str());
    std::snprintf(header + 100, 8, "%07o", type == '5' ? 0755 : 0644);
    std::snprintf(header + 108, 8, "%07o", 0);
    std::snprintf(header + 116, 8, "%07o", 0);
    std::snprintf(header + 124, 12, "%011llo", (unsigned long long) size);
    std::snprintf(header + 136, 12, "%011o", 0);
    header[156] = type;
    std::memcpy(header + 257, "ustar\00000", 8);
    std::memset(header + 148, ' ', 8);
    unsigned sum = 0;
    for (const char c : header)
        sum += uint8_t(c);
    std::snprintf(header + 148, 8, "%06o", sum);
    tar.insert(tar.end(), header, header + tarBlock);
}

std::vector<uint8_t> archiveDirectory(const std::string& dirPath, int compressionLevel)
{
    auto entries = getEntries(dirPath, -1);
    std::sort(entries.begin(), entries.end());

    std::vector<uint8_t> tar;
    for (const auto& path : entries)
    {
        const auto name = "." + path.substr(dirPath.size());
        if (isDirectory(path))
        {
            addTarHeader(tar, name + "/", 0, '5');
            continue;
        }
        const auto data = readFile(path);
        addTarHeader(tar, name, data.size(), '0');
        tar.insert(tar.end(), data.begin(), data.end());
        tar.resize((tar.size() + tarBlock - 1) / tarBlock * tarBlock);
    }
    tar.resize(tar.size() + 2 * tarBlock);

    std::vector<uint8_t> out(ZSTD_compressBound(tar.size()));
    const auto size = ZSTD_compress(out.data(), out.size(), tar.data(), tar.size(), compressionLevel);
    if (ZSTD_isError(size))
        throw Exception("Archiver could not compress: %s", ZSTD_getErrorName(size));
    out.resize(size);
    return out;
}

void archiveDirectory(const std::string& archivePath, const std::string& dirPath, int compressionLevel)
{
    writeFile(archivePath, archiveDirectory(dirPath, compressionLevel));
}

static std::vector<uint8_t> decompress(const std::vector<uint8_t>& data)
{
    ZSTD_DStream* const stream = ZSTD_createDStream();
    DEFER({ ZSTD_freeDStream(stream); });
    ZSTD_initDStream(stream);
    std::vector<uint8_t> out;
    ZSTD_inBuffer in { data.data(), data.size(), 0 };
    for (size_t left = 1; left != 0;)
    {
        const auto used = out.size();
        out.resize(used + (1 << 18));
        ZSTD_outBuffer part { out.data() + used, out.size() - used, 0 };
        left = ZSTD_decompressStream(stream, &part, &in);
        out.resize(used + part.pos);
        if (ZSTD_isError(left))
            throw Exception("Unarchiver could not decompress: %s", ZSTD_getErrorName(left));
        if (left != 0 && in.pos == in.size && part.pos < part.size)
            throw Exception("Unarchiver: the file is cut off");
    }
    return out;
}

void unarchiveToDirectory(const std::vector<uint8_t>& archiveData, const std::string& dirPath)
{
    const auto tar = decompress(archiveData);
    std::string longName;
    for (size_t p = 0; p + tarBlock <= tar.size();)
    {
        const auto* const header = reinterpret_cast<const char*>(tar.data() + p);
        if (header[0] == 0)
            break;
        const auto field = [header](size_t offset, size_t length) { return std::string(header + offset, strnlen(header + offset, length)); };
        const size_t size = std::strtoull(field(124, 12).c_str(), nullptr, 8);
        const char type = header[156];
        std::string name = field(0, 100);
        if (std::memcmp(header + 257, "ustar", 6) == 0 && header[345] != 0)
            name = field(345, 155) + "/" + name;
        p += tarBlock;
        if (size > tar.size() - p)
            throw Exception("Unarchiver: the file is cut off");
        const auto* const data = tar.data() + p;
        p += (size + tarBlock - 1) / tarBlock * tarBlock;

        if (type == 'x')
        {
            // pax records "<length> <key>=<value>\n": only the path matters here
            const std::string records(data, data + size);
            const auto at = records.find(" path=");
            if (at != std::string::npos)
                longName = records.substr(at + 6, records.find('\n', at) - at - 6);
            continue;
        }
        if (!longName.empty())
            std::swap(name, longName);
        longName.clear();

        const auto relative = fs::path(name).lexically_normal();
        if (relative.is_absolute() || relative.empty() || *relative.begin() == "..")
            throw Exception("Unarchiver does not support this path: %s", name.c_str());
        const auto target = join(dirPath, relative.generic_string());
        if (type == '5')
        {
            createDirectories(target);
        }
        else if (type == '0' || type == 0)
        {
            createDirectories(getDirectory(target));
            if (size > 0)
                writeFile(target, std::vector<uint8_t>(data, data + size));
        }
    }
}

void unarchiveToDirectory(const std::string& archivePath, const std::string& dirPath)
{
    unarchiveToDirectory(readFile(archivePath), dirPath);
}

// ---------------------------------------------------------------------------------------------------------------------

int getLogicalCoreCount() { return 1; }
void setThreadName(const std::string&) {}
std::string getStackTrace() { return ""; }

double getTime()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

double getUnixTime()
{
    return std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();
}

double getThreadTime() { return getTime(); }
void sleep(double) {}
std::string getOperatingSystemInfo() { return "WebAssembly"; }

void openBrowser([[maybe_unused]] const std::string& url)
{
#ifdef __EMSCRIPTEN__
    EM_ASM({ window.open(UTF8ToString($0), "_blank", "noopener"); }, url.c_str());
#endif
}

void openDirectory(const std::string&) {}
void runProcessDetached(const std::string&) {}
void init() {}
} // namespace rack::system
