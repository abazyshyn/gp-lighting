#include "pch.h"

#include "common.h"

namespace Utils
{

    std::filesystem::path GetExecutableDirectory()
    {
        wchar_t buffer[MAX_PATH];
        DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
        if (!length || length == MAX_PATH)
        {
            return std::filesystem::path{};
        }
        return std::filesystem::path(buffer).parent_path();
    }

} // namespace Utils
