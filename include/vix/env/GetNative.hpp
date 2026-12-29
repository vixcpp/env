#ifndef VIX_ENV_GET_NATIVE_HPP
#define VIX_ENV_GET_NATIVE_HPP
#include <vix/env/EnvResult.hpp>
#include <string>
#include <string_view>

namespace vix::env
{
#ifdef _WIN32
  using NativeEnvironmentString = std::wstring;
#else
  using NativeEnvironmentString = std::string;
#endif
  using EnvNativeStringResult = vix::error::Result<NativeEnvironmentString>;

  // Read an owned OS-native value: UTF-16 on Windows, unchanged bytes on POSIX.
  // Keys use UTF-8 on Windows and unchanged bytes on POSIX. OS-native names
  // such as ProgramFiles(x86) are supported. Empty keys, NUL, '=' and keys
  // longer than 32767 bytes are rejected (as is invalid UTF-8 on Windows).
  // Missing and present-empty values are distinct. Values are bounded to
  // 1 Mi native code units; a repeatedly growing Windows value fails explicitly.
  // Concurrent mutation requires the same external synchronization as get().
  // Legacy get/set encoding and validation behavior remain unchanged.
  [[nodiscard]] EnvNativeStringResult get_native(std::string_view key);
}
#endif
