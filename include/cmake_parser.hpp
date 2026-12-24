#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace sec3 {

struct Repository {
    std::string declaration;
    std::string url;
    std::string revision;
    std::size_t line = 0;
};

struct ParseResult {
    std::vector<Repository> repositories;
    std::vector<std::string> warnings;
};

// Reads FetchContent_Declare calls and extracts their GIT_REPOSITORY and GIT_TAG.
ParseResult parse_cmake(const std::string& source);

// Canonicalizes common HTTPS, SSH and SCP-style Git URLs for comparison.
std::string normalize_repository_url(std::string url);

} // namespace sec3
