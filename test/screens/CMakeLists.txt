cmake_minimum_required(VERSION 3.16)
project(papwick-screens LANGUAGES C CXX)

# Builds the firmware UI for the PC with host stubs and renders the screens to PNG files.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

get_filename_component(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../.. ABSOLUTE)
set(M5GFX ${ROOT}/.pio/libdeps/papwick/M5GFX/src)
if(NOT EXISTS ${M5GFX})
  message(FATAL_ERROR "M5GFX is missing. Run 'make build' once.")
endif()
set(VERSION "dev" CACHE STRING "Firmware version")

file(GLOB GFX_SRC ${M5GFX}/lgfx/v1/*.cpp ${M5GFX}/lgfx/utility/*.c ${M5GFX}/lgfx/Fonts/efont/*.c
     ${M5GFX}/lgfx/Fonts/IPA/*.c)
add_library(gfx STATIC ${GFX_SRC})
target_include_directories(gfx PUBLIC ${M5GFX})
target_compile_definitions(gfx PUBLIC LGFX_LINUX_FB)

file(GLOB LIB_DIRS LIST_DIRECTORIES true ${ROOT}/lib/*/src)
file(GLOB APP_SRC ${ROOT}/src/apps/*/*.cpp)
file(GLOB LIB_SRC ${ROOT}/lib/*/src/*.cpp)
list(FILTER LIB_SRC EXCLUDE REGEX "/BoardSupport/")
add_executable(screens Screens.cpp Host.cpp ${ROOT}/src/main.cpp ${ROOT}/src/shell/Shell.cpp
               ${ROOT}/src/shell/Launcher.cpp ${ROOT}/src/shell/SettingsApp.cpp ${ROOT}/src/shell/Net.cpp ${APP_SRC}
               ${LIB_SRC})
target_include_directories(screens PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/stubs ${ROOT}/src ${LIB_DIRS})
target_compile_definitions(screens PRIVATE ENABLE_SERIAL_LOG LOG_LEVEL=0 PAPWICK_VERSION="${VERSION}")
target_link_libraries(screens PRIVATE gfx -Wl,--wrap=time)
