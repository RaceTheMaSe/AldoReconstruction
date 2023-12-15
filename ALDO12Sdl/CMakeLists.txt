cmake_minimum_required(VERSION 3.16)
include(ExternalProject)

project(AldoSDL LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(BUILD_SHARED_LIBS ON)
set(CMAKE_SKIP_RPATH OFF)

cmake_policy(PUSH)
cmake_policy(SET CMP0077 NEW)

set(CMAKE_DEBUG_POSTFIX "d")
set(CMAKE_RELWITHDEBINFO_POSTFIX "")
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS "ON")

message(STATUS "Toolchain: ${TOOLCHAIN_PREFIX}")
if(TOOLCHAIN_PREFIX STREQUAL "")
find_package(ZLIB REQUIRED)
find_package(PNG REQUIRED)
find_package(SDL2 REQUIRED)
find_package(OpenGL REQUIRED)
else() # self-contained build
ExternalProject_Add(zlib
PREFIX "${CMAKE_CURRENT_BINARY_DIR}/zlib"
SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/zlib-1.3"
CONFIGURE_COMMAND 
  "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/zlib-1.3/configure"
  "--prefix=${CMAKE_CURRENT_BINARY_DIR}/lib-install"
BUILD_COMMAND 
BUILD_IN_SOURCE TRUE
)

ExternalProject_Add(lib-png-build
PREFIX "${CMAKE_CURRENT_BINARY_DIR}/libpng"
DEPENDS zlib
SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/libpng-1.6.39"
CONFIGURE_COMMAND 
  "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/libpng-1.6.39/configure"
  "--prefix=${CMAKE_CURRENT_BINARY_DIR}/lib-install"
BUILD_COMMAND 
BUILD_IN_SOURCE TRUE
)

ExternalProject_Add(sdl2-ttf
PREFIX "${CMAKE_CURRENT_BINARY_DIR}/sdl2-ttf"
SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/SDL2_ttf-2.20.2"
CONFIGURE_COMMAND 
  "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/SDL2_ttf-2.20.2/configure"
  "--prefix=${CMAKE_CURRENT_BINARY_DIR}/lib-install"
BUILD_COMMAND 
BUILD_IN_SOURCE TRUE
)

set(SDL2_LIBRARIES "SDL2" "SDL2main")
endif()

add_definitions(-DDEBUG_BUILD) # debug build as long as its in this non functional crappy state

# sources
file(GLOB ALDO_SDL_SOURCES
    "src/*.h"
    "src/*.cpp")
# list(FILTER ALDO_SDL_SOURCES EXCLUDE REGEX ".*readAldo\\.cpp$")

# build SDL2-image and SDL2 as configure, make projects
ExternalProject_Add(sdl2
PREFIX "${CMAKE_CURRENT_BINARY_DIR}/sdl2"
SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/SDL2-2.0.20"
CONFIGURE_COMMAND 
  "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/SDL2-2.0.20/configure"
  "--prefix=${CMAKE_CURRENT_BINARY_DIR}/lib-install"
BUILD_COMMAND
BUILD_IN_SOURCE TRUE
)

ExternalProject_Add(sdl2-image
PREFIX "${CMAKE_CURRENT_BINARY_DIR}/sdl2-image"
DEPENDS sdl2
SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/SDL2_image-2.0.5"
CONFIGURE_COMMAND 
  "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/SDL2_image-2.0.5/configure"
  "--prefix=${CMAKE_CURRENT_BINARY_DIR}/lib-install"
BUILD_COMMAND 
BUILD_IN_SOURCE TRUE
)

# binary
add_executable(${PROJECT_NAME})
add_dependencies(${PROJECT_NAME} sdl2 sdl2-image)
if(TOOLCHAIN_PREFIX STREQUAL "")
add_dependencies(${PROJECT_NAME} lib-png-build zlib sdl2-ttf)
endif()

target_sources(${PROJECT_NAME} PRIVATE ${ALDO_SDL_SOURCES})

target_include_directories(${PROJECT_NAME} PUBLIC ".")
target_include_directories(${PROJECT_NAME} PUBLIC ${PNG_PNG_INCLUDE_DIR})
target_include_directories(${PROJECT_NAME} PUBLIC ${SDL2_INCLUDE_DIRS})
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_BINARY_DIR}/lib-install/include)
target_link_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_BINARY_DIR}/lib-install/lib)

if(MSVC)
  add_definitions(-D_USE_MATH_DEFINES)
  add_definitions(-D_CRT_SECURE_NO_WARNINGS)
  add_definitions(-D_CRT_NONSTDC_NO_DEPRECATE)
  add_definitions(-D_ITERATOR_DEBUG_LEVEL=0)
  add_definitions(-DNOMINMAX)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /MP7")
endif()

if(WIN32)
  if(MSVC)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /SUBSYSTEM:CONSOLE /ENTRY:mainCRTStartup" )
  else()
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -mwindows")
  endif()
endif()

target_link_libraries(${PROJECT_NAME} png z ${SDL2_LIBRARIES} SDL2_image SDL2_ttf) #GL GLU
 # debug compile option
target_compile_options(${PROJECT_NAME} PRIVATE -g)

# installation
install(TARGETS ${PROJECT_NAME} DESTINATION bin)

cmake_policy(POP)
