#include "cmake_parser.hpp"

#include <gtest/gtest.h>

TEST(CMakeParser, ExtractsRepositoryAndTagAcrossLines) {
    const auto result = sec3::parse_cmake(R"cmake(
FetchContent_Declare(
  fmt
  GIT_REPOSITORY https://github.com/fmtlib/fmt.git
  GIT_TAG 10.2.1
)
)cmake");
    ASSERT_EQ(result.repositories.size(), 1u);
    EXPECT_EQ(result.repositories[0].declaration, "fmt");
    EXPECT_EQ(result.repositories[0].url, "https://github.com/fmtlib/fmt.git");
    EXPECT_EQ(result.repositories[0].revision, "10.2.1");
    EXPECT_EQ(result.repositories[0].line, 2u);
}

TEST(CMakeParser, IgnoresCommentsAndAcceptsCommandCase) {
    const auto result = sec3::parse_cmake(R"cmake(
# FetchContent_Declare(fake GIT_REPOSITORY https://fake.example/x)
fetchcontent_declare(real GIT_REPOSITORY git@github.com:org/repo.git)
)cmake");
    ASSERT_EQ(result.repositories.size(), 1u);
    EXPECT_EQ(result.repositories[0].declaration, "real");
}

TEST(CMakeParser, ReportsDeclarationWithoutGitRepository) {
    const auto result = sec3::parse_cmake("FetchContent_Declare(local SOURCE_DIR ../local)");
    EXPECT_TRUE(result.repositories.empty());
    ASSERT_EQ(result.warnings.size(), 1u);
}

TEST(CMakeParser, NormalizesCommonGitHubUrlForms) {
    EXPECT_EQ(sec3::normalize_repository_url("git@github.com:Org/Repo.git"), "https://github.com/org/repo");
    EXPECT_EQ(sec3::normalize_repository_url("https://github.com/Org/Repo/"), "https://github.com/org/repo");
}
