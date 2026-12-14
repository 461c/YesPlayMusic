cmake_minimum_required(VERSION 3.20)
project(YesPlayMusicWebView2 LANGUAGES CXX)

include(FetchContent)
set(WEBVIEW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(WEBVIEW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(WEBVIEW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(WEBVIEW_BUILD_SHARED_LIBRARY OFF CACHE BOOL "" FORCE)
set(WEBVIEW_BUILD_STATIC_LIBRARY ON CACHE BOOL "" FORCE)
set(WEBVIEW_USE_BUILTIN_MSWEBVIEW2 ON CACHE BOOL "" FORCE)
set(WEBVIEW_MSWEBVIEW2_VERSION "1.0.1150.38" CACHE STRING "" FORCE)

FetchContent_Declare(
  webview
  GIT_REPOSITORY https://github.com/webview/webview.git
  GIT_TAG f244320ab0d82fdab98a094e02996fc26d0ffd0c
  GIT_SHALLOW FALSE
)
FetchContent_MakeAvailable(webview)

add_executable(YesPlayMusic WIN32 host.cpp)
target_compile_features(YesPlayMusic PRIVATE cxx_std_17)
target_link_libraries(YesPlayMusic PRIVATE webview::core_static ws2_32)
target_compile_definitions(YesPlayMusic PRIVATE UNICODE _UNICODE)
if(MSVC)
  target_compile_options(YesPlayMusic PRIVATE /W4 /permissive- /utf-8)
endif()
