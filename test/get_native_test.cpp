#include <vix/env/GetNative.hpp>
#include <vix/error/ErrorCode.hpp>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace
{
  void require(bool condition, const char *message)
  { if (!condition) throw std::runtime_error(message); }
  constexpr const char *key = "VIX_ENV_NATIVE_VALUE_TEST";
#ifdef _WIN32
  constexpr const wchar_t *wideKey = L"VIX_ENV_NATIVE_VALUE_TEST";
  void write(const vix::env::NativeEnvironmentString *value)
  { require(SetEnvironmentVariableW(wideKey, value ? value->c_str() : nullptr) != 0, "cannot write native test environment"); }
#else
  void write(const vix::env::NativeEnvironmentString *value)
  { require((value ? ::setenv(key, value->c_str(), 1) : ::unsetenv(key)) == 0, "cannot write native test environment"); }
#endif
  struct Restore
  {
    vix::env::EnvNativeStringResult previous{vix::env::get_native(key)};
    ~Restore()
    {
      try { write(previous ? &previous.value() : nullptr); } catch (...) {}
    }
  };
}
int main()
{
  try
  {
    Restore restore;
    write(nullptr);
    const auto missing = vix::env::get_native(key);
    require(!missing && missing.error().code() == vix::error::ErrorCode::NotFound, "missing native value lost its error category");
    const vix::env::NativeEnvironmentString empty;
    write(&empty);
    const auto present = vix::env::get_native(key);
    require(present && present.value().empty(), "present empty native value was treated as missing");
#ifdef _WIN32
    const std::wstring text = L"C:\\SDK tools\\\u03bb\\\u4e2d\U0001f642";
#else
    const std::string text = "/SDK tools/\xce\xbb/\xe4\xb8\xad\xf0\x9f\x99\x82";
#endif
    write(&text);
    const auto owned = vix::env::get_native(key);
    require(owned && owned.value() == text, "native environment lost Unicode code units or path separators");
    const vix::env::NativeEnvironmentString longValue(4096, static_cast<vix::env::NativeEnvironmentString::value_type>('x'));
    write(&longValue);
    const auto grown = vix::env::get_native(key);
    require(grown && grown.value() == longValue, "native environment truncated a growing acquisition buffer");
#ifndef _WIN32
    const std::string tooLarge(1024 * 1024 + 1, 'x');
    write(&tooLarge);
    require(!vix::env::get_native(key), "native environment exceeded its value budget");
#endif
    write(nullptr);
    require(owned.value() == text, "native environment result borrowed process storage");
    for (const auto invalid : {std::string_view{}, std::string_view{"A=B"}, std::string_view{"1KEY"}, std::string_view{"A\0B", 3}})
      require(!vix::env::get_native(invalid), "invalid native key was accepted");
    const auto path = vix::env::get_native("PATH");
    require(path || path.error().code() == vix::error::ErrorCode::NotFound, "ordinary native PATH acquisition failed");
    std::cout << "native environment encoding, ownership, empty and missing values passed\n";
  }
  catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
