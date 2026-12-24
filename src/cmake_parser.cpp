#include "cmake_parser.hpp"

#include <algorithm>
#include <cctype>
#include <string_view>
#include <utility>

namespace sec3 {
namespace {

enum class LexState { Normal, Quote, Bracket, LineComment, BracketComment };

std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

bool is_space(char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; }

struct Token {
    std::string value;
    std::size_t line;
};

std::vector<Token> tokenize(const std::string& text) {
    std::vector<Token> tokens;
    std::string current;
    std::size_t line = 1, token_line = 1;
    LexState state = LexState::Normal;
    int bracket_depth = 0;

    auto flush = [&] {
        if (!current.empty()) {
            tokens.push_back({current, token_line});
            current.clear();
        }
    };

    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '\n') ++line;

        if (state == LexState::LineComment) {
            if (c == '\n') state = LexState::Normal;
            continue;
        }
        if (state == LexState::BracketComment) {
            if (c == ']' && bracket_depth > 0 && i + static_cast<std::size_t>(bracket_depth) + 1 < text.size()) {
                const auto end = text.find(']', i + 1);
                if (end != std::string::npos && end - i == static_cast<std::size_t>(bracket_depth) + 1) {
                    i = end;
                    state = LexState::Normal;
                }
            }
            continue;
        }
        if (state == LexState::Quote) {
            if (c == '\\' && i + 1 < text.size()) {
                current.push_back(text[++i]);
                if (text[i] == '\n') ++line;
            } else if (c == '"') {
                flush();
                state = LexState::Normal;
            } else {
                current.push_back(c);
            }
            continue;
        }
        if (state == LexState::Bracket) {
            if (c == ']' && bracket_depth > 0 && i + static_cast<std::size_t>(bracket_depth) + 1 < text.size()) {
                const auto end = text.find(']', i + 1);
                if (end != std::string::npos && end - i == static_cast<std::size_t>(bracket_depth) + 1) {
                    flush();
                    i = end;
                    state = LexState::Normal;
                } else current.push_back(c);
            } else current.push_back(c);
            continue;
        }

        if (c == '#') {
            flush();
            // CMake bracket comments have the form #[=[ ... ]=].
            std::size_t eq = i + 1;
            while (eq < text.size() && text[eq] == '=') ++eq;
            if (eq < text.size() && text[eq] == '[') {
                bracket_depth = static_cast<int>(eq - (i + 1));
                state = LexState::BracketComment;
                i = eq;
            } else state = LexState::LineComment;
            continue;
        }
        if (c == '"') {
            flush();
            token_line = line;
            state = LexState::Quote;
            continue;
        }
        if (c == '[') {
            std::size_t eq = i + 1;
            while (eq < text.size() && text[eq] == '=') ++eq;
            if (eq < text.size() && text[eq] == '[') {
                flush();
                token_line = line;
                bracket_depth = static_cast<int>(eq - (i + 1));
                state = LexState::Bracket;
                i = eq;
                continue;
            }
        }
        if (c == '(' || c == ')') {
            flush();
            tokens.push_back({std::string(1, c), line});
        } else if (is_space(c) || c == ';') {
            flush();
        } else {
            if (current.empty()) token_line = line;
            current.push_back(c);
        }
    }
    flush();
    return tokens;
}

} // namespace

std::string normalize_repository_url(std::string url) {
    const auto first = url.find_first_not_of(" \t\r\n\"'");
    if (first == std::string::npos) return {};
    const auto last = url.find_last_not_of(" \t\r\n\"'");
    url = url.substr(first, last - first + 1);
    if (url.rfind("git@github.com:", 0) == 0) url.replace(0, 15, "https://github.com/");
    if (url.rfind("ssh://git@github.com/", 0) == 0) url.replace(0, 21, "https://github.com/");
    if (url.rfind("http://github.com/", 0) == 0) url.replace(0, 18, "https://github.com/");
    while (!url.empty() && url.back() == '/') url.pop_back();
    if (url.size() >= 4 && lower(url.substr(url.size() - 4)) == ".git") url.resize(url.size() - 4);
    return lower(url);
}

ParseResult parse_cmake(const std::string& source) {
    const auto tokens = tokenize(source);
    ParseResult result;
    for (std::size_t i = 0; i + 2 < tokens.size(); ++i) {
        if (lower(tokens[i].value) != "fetchcontent_declare" || tokens[i + 1].value != "(") continue;
        const std::size_t start = i;
        const std::size_t line = tokens[i].line;
        std::size_t j = i + 2;
        int depth = 1;
        std::vector<std::string> args;
        for (; j < tokens.size() && depth > 0; ++j) {
            if (tokens[j].value == "(") ++depth;
            else if (tokens[j].value == ")") --depth;
            else args.push_back(tokens[j].value);
        }
        if (depth != 0) {
            result.warnings.push_back("Строка " + std::to_string(line) + ": незакрытая FetchContent_Declare");
            continue;
        }
        i = j - 1;
        if (args.empty()) {
            result.warnings.push_back("Строка " + std::to_string(line) + ": отсутствует имя зависимости");
            continue;
        }
        Repository repo;
        repo.declaration = args.front();
        repo.line = line;
        for (std::size_t k = 1; k < args.size(); ++k) {
            const auto key = lower(args[k]);
            if ((key == "git_repository" || key == "git_tag") && k + 1 < args.size()) {
                if (key == "git_repository") repo.url = args[++k];
                else repo.revision = args[++k];
            }
        }
        if (repo.url.empty()) {
            result.warnings.push_back("Строка " + std::to_string(line) + " (" + repo.declaration + "): нет GIT_REPOSITORY");
        } else result.repositories.push_back(std::move(repo));
        (void)start;
    }
    return result;
}

} // namespace sec3
