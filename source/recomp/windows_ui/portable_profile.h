#pragma once
#include <filesystem>
#include <string>

namespace kofxi::desktop {
enum class ProfilePart { system, bindings };
// The existing menu codecs own the mapping of controls and settings to their legacy text.
std::string profile_text(const std::filesystem::path& path, ProfilePart part);
bool store_profile(const std::filesystem::path& path, ProfilePart part, const std::string& text);
}
