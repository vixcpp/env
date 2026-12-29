#include <vix/env/GetNative.hpp>
#include <vix/error/ErrorCode.hpp>
#include <cstdlib>
#include <cstdio>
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

  void check_name(std::string_view name, const vix::env::NativeEnvironmentString &nativeName)
  {
    const auto previous = vix::env::get_native(name);
    require(previous || previous.error().code() == vix::error::ErrorCode::NotFound,
            "OS-native environment name was rejected");
    const auto set = [&nativeName](const vix::env::NativeEnvironmentString *value) {
#ifdef _WIN32
      return SetEnvironmentVariableW(nativeName.c_str(), value ? value->c_str() : nullptr) != 0;
#else
      return (value ? ::setenv(nativeName.c_str(), value->c_str(), 1) : ::unsetenv(nativeName.c_str())) == 0;
#endif
    };
    const vix::env::NativeEnvironmentString value(12, static_cast<vix::env::NativeEnvironmentString::value_type>('x'));
    require(set(&value), "cannot set native-name test value");
    const auto observed = vix::env::get_native(name);
    require(set(previous ? &previous.value() : nullptr), "cannot restore native-name test value");
    require(observed && observed.value() == value, "OS-native environment name was not decoded faithfully");
  }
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
    for (const auto invalid : {std::string_view{}, std::string_view{"A=B"}, std::string_view{"A\0B", 3}})
    {
      const auto rejected = vix::env::get_native(invalid);
      require(!rejected && rejected.error().code() == vix::error::ErrorCode::InvalidArgument,
              "invalid native key lost its error category");
    }
    const auto oversizedKey = vix::env::get_native(std::string(32768, 'a'));
    require(!oversizedKey && oversizedKey.error().code() == vix::error::ErrorCode::InvalidArgument,
            "oversized native key was accepted");
#ifdef _WIN32
    check_name("ProgramFiles(x86)", L"ProgramFiles(x86)");
    check_name("1VIX_NATIVE_ENV", L"1VIX_NATIVE_ENV");
    check_name("VIX_ENV_\xce\xbb_\xe4\xb8\xad", L"VIX_ENV_\u03bb_\u4e2d");
    const auto invalidUtf8 = vix::env::get_native("VIX_ENV_\xff");
    require(!invalidUtf8 && invalidUtf8.error().code() == vix::error::ErrorCode::InvalidArgument,
            "invalid UTF-8 Windows environment name was accepted");
#else
    check_name("ProgramFiles(x86)", "ProgramFiles(x86)");
    check_name("1VIX_NATIVE_ENV", "1VIX_NATIVE_ENV");
    check_name("VIX_ENV_\xce\xbb_\xe4\xb8\xad", "VIX_ENV_\xce\xbb_\xe4\xb8\xad");
    check_name("VIX_ENV_\xff", "VIX_ENV_\xff");
#endif
    const auto path = vix::env::get_native("PATH");
    require(path || path.error().code() == vix::error::ErrorCode::NotFound, "ordinary native PATH acquisition failed");
    std::puts("native environment names, encoding, ownership, empty and missing values passed");
  }
  catch (const std::exception &error) { std::fprintf(stderr, "%s\n", error.what()); return 1; }
}
