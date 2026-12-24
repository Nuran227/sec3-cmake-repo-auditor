#include "cmake_parser.hpp"

#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {
std::string json_escape(const std::string& value) {
    std::string out;
    for (char c : value) {
        if (c == '"' || c == '\\') { out.push_back('\\'); out.push_back(c); }
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else out.push_back(c);
    }
    return out;
}

bool read_file(const std::string& path, std::string& data) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::ostringstream buffer;
    buffer << in.rdbuf();
    data = buffer.str();
    return true;
}

void usage() {
    std::cerr << "Использование:\n"
              << "  cmake-repo-auditor scan <CMakeLists.txt> [--json]\n"
              << "  cmake-repo-auditor check <CMakeLists.txt> <allowed-repositories.txt>\n"
              << "  cmake-repo-auditor generate <CMakeLists.txt> <output-list.txt>\n";
}
}

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    if (argc < 3) { usage(); return 2; }
    const std::string command = argv[1];
    std::string source;
    if (!read_file(argv[2], source)) {
        std::cerr << "Не удалось открыть файл: " << argv[2] << '\n';
        return 2;
    }
    const auto parsed = sec3::parse_cmake(source);

    if (command == "scan") {
        const bool json = argc >= 4 && std::string(argv[3]) == "--json";
        if (json) {
            std::cout << "[\n";
            for (std::size_t i = 0; i < parsed.repositories.size(); ++i) {
                const auto& r = parsed.repositories[i];
                std::cout << "  {\"name\":\"" << json_escape(r.declaration) << "\",\"url\":\""
                          << json_escape(r.url) << "\",\"revision\":\"" << json_escape(r.revision)
                          << "\",\"line\":" << r.line << "}" << (i + 1 == parsed.repositories.size() ? "\n" : ",\n");
            }
            std::cout << "]\n";
        } else {
            std::cout << "Найдено репозиториев: " << parsed.repositories.size() << "\n";
            for (const auto& r : parsed.repositories)
                std::cout << r.declaration << "\t" << r.url << "\t" << r.revision << "\tстрока " << r.line << '\n';
        }
        for (const auto& warning : parsed.warnings) std::cerr << "Предупреждение: " << warning << '\n';
        return 0;
    }

    if (command == "generate") {
        if (argc < 4) { usage(); return 2; }
        std::ofstream out(argv[3]);
        if (!out) { std::cerr << "Не удалось создать файл: " << argv[3] << '\n'; return 2; }
        out << "# Разрешённые Git-репозитории; одна ссылка на строку\n";
        std::set<std::string> seen;
        for (const auto& r : parsed.repositories) {
            const auto normalized = sec3::normalize_repository_url(r.url);
            if (seen.insert(normalized).second) out << normalized << '\n';
        }
        std::cout << "Список записан: " << argv[3] << '\n';
        return 0;
    }

    if (command == "check") {
        if (argc < 4) { usage(); return 2; }
        std::string allowed_text;
        if (!read_file(argv[3], allowed_text)) { std::cerr << "Не удалось открыть список: " << argv[3] << '\n'; return 2; }
        std::set<std::string> allowed;
        std::istringstream lines(allowed_text);
        std::string line;
        while (std::getline(lines, line)) {
            const auto hash = line.find('#');
            if (hash != std::string::npos) line.resize(hash);
            const auto normalized = sec3::normalize_repository_url(line);
            if (!normalized.empty()) allowed.insert(normalized);
        }
        bool rejected = false;
        for (const auto& r : parsed.repositories) {
            if (!allowed.count(sec3::normalize_repository_url(r.url))) {
                std::cout << "ЗАПРЕЩЁН: " << r.declaration << " -> " << r.url << " (строка " << r.line << ")\n";
                rejected = true;
            }
        }
        if (!rejected) std::cout << "Все Git-репозитории разрешены.\n";
        for (const auto& warning : parsed.warnings) std::cerr << "Предупреждение: " << warning << '\n';
        return rejected ? 1 : 0;
    }
    usage();
    return 2;
}

