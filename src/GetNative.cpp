#include <vix/env/GetNative.hpp>
#include <vix/env/EnvError.hpp>
#include <vix/env/detail/Raw.hpp>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace vix::env
{
  EnvNativeStringResult get_native(std::string_view key)
  {
    if (key.empty()) return make_env_error(EnvErrorCode::EmptyKey, "environment key cannot be empty");
    const auto letter = [](char value) {
      return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') || value == '_';
    };
    if (key.size() > 32767 || !letter(key.front()))
      return make_env_error(EnvErrorCode::InvalidKey, "native environment key is invalid");
    for (const char value : key)
      if (!letter(value) && !(value >= '0' && value <= '9'))
        return make_env_error(EnvErrorCode::InvalidKey, "native environment key is invalid");
    constexpr std::size_t limit = 1024 * 1024;
#ifdef _WIN32
    const std::wstring name(key.begin(), key.end());
    DWORD capacity = 256;
    for (unsigned attempt = 0; attempt != 3; ++attempt)
    {
      std::wstring value(static_cast<std::size_t>(capacity), L'\0');
      SetLastError(ERROR_SUCCESS);
      const DWORD size = GetEnvironmentVariableW(name.c_str(), value.data(), capacity);
      if (size == 0)
      {
        const DWORD error = GetLastError();
        if (error == ERROR_SUCCESS) return std::wstring{};
        if (error == ERROR_ENVVAR_NOT_FOUND)
          return make_env_error(EnvErrorCode::NotFound, "environment variable was not found");
        return make_env_error(EnvErrorCode::FileReadFailed, "cannot read native environment value");
      }
      if (size >= capacity)
      {
        if (size > limit + 1)
          return make_env_error(EnvErrorCode::InvalidValue, "native environment value exceeds 1 Mi code units");
        capacity = size;
        continue;
      }
      value.resize(static_cast<std::size_t>(size));
      return value;
    }
    return make_env_error(EnvErrorCode::InvalidValue, "native environment value changed repeatedly during acquisition");
#else
    const std::string name{key};
    const char *value = detail::raw_getenv(name.c_str());
    if (!value) return make_env_error(EnvErrorCode::NotFound, "environment variable was not found");
    std::size_t size = 0;
    while (size <= limit && value[size] != '\0') ++size;
    if (size > limit)
      return make_env_error(EnvErrorCode::InvalidValue, "native environment value exceeds 1 Mi code units");
    return std::string{value, size};
#endif
  }
}
