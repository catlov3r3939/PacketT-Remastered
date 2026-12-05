#pragma once

#include <arpa/inet.h>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>

struct advPacket {
    char identifier[3];
    char label[11];
};

// One byte on the wire. Keep these numeric values stable once files are sent
// between different versions of the program.
enum class FileExtension : std::uint8_t {
    Unknown = 0,
    Txt,
    Pdf,
    Doc,
    Docx,
    Rtf,
    Od,       // .odt
    Csv,
    Tsv,
    Json,
    Xml,
    Yaml,
    Yml,
    Html,
    Htm,
    Css,
    Js,
    Ts,
    C,
    H,
    Cpp,
    Hpp,
    Cxx,
    Hxx,
    Py,
    Java,
    Class,
    Jar,
    Cs,
    Go,
    Rs,
    Php,
    Sh,
    Bat,
    Sql,
    Md,
    Log,
    Ini,
    Conf,
    Toml,
    Bin,
    Dat,
    Zip,
    Gz,
    Tar,
    Rar,
    SevenZ,
    Png,
    Jpg,
    Jpeg,
    Gif,
    Bmp,
    Svg,
    Webp,
    Ico,
    Mp3,
    Wav,
    Ogg,
    Flac,
    Mp4,
    M4v,
    Mkv,
    Mov,
    Avi,
    Webm,
    Wmv,
    Ppt,
    Pptx,
    Xls,
    Xlsx,
    Ods,
    Odp,
    Exe,
    Dll,
    So,
    A,
    Obj,
    O
};

std::string shortPathintoFull(const std::string& text);

inline FileExtension fileExtensionFromString(std::string extension) {
    if (!extension.empty() && extension.front() == '.') {
        extension.erase(extension.begin());
    }
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });

    static const std::unordered_map<std::string, FileExtension> extensions = {
        {"txt", FileExtension::Txt}, {"pdf", FileExtension::Pdf},
        {"doc", FileExtension::Doc}, {"docx", FileExtension::Docx},
        {"rtf", FileExtension::Rtf}, {"odt", FileExtension::Od},
        {"csv", FileExtension::Csv}, {"tsv", FileExtension::Tsv},
        {"json", FileExtension::Json}, {"xml", FileExtension::Xml},
        {"yaml", FileExtension::Yaml}, {"yml", FileExtension::Yml},
        {"html", FileExtension::Html}, {"htm", FileExtension::Htm},
        {"css", FileExtension::Css}, {"js", FileExtension::Js},
        {"ts", FileExtension::Ts}, {"c", FileExtension::C},
        {"h", FileExtension::H}, {"cpp", FileExtension::Cpp},
        {"hpp", FileExtension::Hpp}, {"cxx", FileExtension::Cxx},
        {"hxx", FileExtension::Hxx}, {"py", FileExtension::Py},
        {"java", FileExtension::Java}, {"class", FileExtension::Class},
        {"jar", FileExtension::Jar}, {"cs", FileExtension::Cs},
        {"go", FileExtension::Go}, {"rs", FileExtension::Rs},
        {"php", FileExtension::Php}, {"sh", FileExtension::Sh},
        {"bat", FileExtension::Bat}, {"sql", FileExtension::Sql},
        {"md", FileExtension::Md}, {"log", FileExtension::Log},
        {"ini", FileExtension::Ini}, {"conf", FileExtension::Conf},
        {"toml", FileExtension::Toml}, {"bin", FileExtension::Bin},
        {"dat", FileExtension::Dat}, {"zip", FileExtension::Zip},
        {"gz", FileExtension::Gz}, {"tar", FileExtension::Tar},
        {"rar", FileExtension::Rar}, {"7z", FileExtension::SevenZ},
        {"png", FileExtension::Png}, {"jpg", FileExtension::Jpg},
        {"jpeg", FileExtension::Jpeg}, {"gif", FileExtension::Gif},
        {"bmp", FileExtension::Bmp}, {"svg", FileExtension::Svg},
        {"webp", FileExtension::Webp}, {"ico", FileExtension::Ico},
        {"mp3", FileExtension::Mp3}, {"wav", FileExtension::Wav},
        {"ogg", FileExtension::Ogg}, {"flac", FileExtension::Flac},
        {"mp4", FileExtension::Mp4}, {"m4v", FileExtension::M4v},
        {"mkv", FileExtension::Mkv}, {"mov", FileExtension::Mov},
        {"avi", FileExtension::Avi}, {"webm", FileExtension::Webm},
        {"wmv", FileExtension::Wmv}, {"ppt", FileExtension::Ppt},
        {"pptx", FileExtension::Pptx}, {"xls", FileExtension::Xls},
        {"xlsx", FileExtension::Xlsx}, {"ods", FileExtension::Ods},
        {"odp", FileExtension::Odp}, {"exe", FileExtension::Exe},
        {"dll", FileExtension::Dll}, {"so", FileExtension::So},
        {"a", FileExtension::A}, {"obj", FileExtension::Obj},
        {"o", FileExtension::O}
    };

    const auto it = extensions.find(extension);
    return it == extensions.end() ? FileExtension::Unknown : it->second;
}

void print(const std::string& str);

void clearTerminal();

std::string input();

int init();
// 0 is sender, 1 is receiver

int broadcast_adv(int sock_fd, const std::string& label);

int adv(std::string name);

int sendAll(int sock_fd, const void* data, int len);

uint64_t recvSize(int sock_fd);
// Returns first bytes in stream, which is full size.

int recvAll(int sock_fd, void *data, int len);

int findDevice(const std::string& name);
// Will listen for UDP broadcast and will look in their packets for the label. If found, returns address of device.

void setRecvTimeout(int sock_fd);

std::optional<std::fstream> openFile(const std::string& path, std::ios_base::openmode flags);

int readFile(std::fstream& file, char* buffer, size_t size);

int moveReadPointer(std::fstream& file, size_t offset, const std::string& path);

uint64_t getFileSize(const std::string& path);

std::filesystem::path askUserPath();

std::string getDeviceLabel();

std::string askForLabel();


