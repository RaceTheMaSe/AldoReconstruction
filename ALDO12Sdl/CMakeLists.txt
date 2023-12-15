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

set(CONFIGURE_PREFIX "--prefix=${CMAKE_CURRENT_BINARY_DIR}/lib-install")
set(THIRDPARTY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty")
set(IS_SELF_CONTAINED (NOT EXISTS TOOLCHAIN_PREFIX OR TOOLCHAIN_PREFIX STREQUAL ""))
if(IS_SELF_CONTAINED)
  find_package(ZLIB REQUIRED)
  find_package(PNG REQUIRED)
  find_package(SDL2 REQUIRED)
  find_package(SDL_image REQUIRED)
  find_package(OpenGL REQUIRED)
  set(CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
  find_package(SDL2TTF REQUIRED) # SDL_ttf finds SDL1.x only at the time of writing
else() # self-contained build
  ExternalProject_Add(zlib
    PREFIX "${CMAKE_CURRENT_BINARY_DIR}/zlib"
    SOURCE_DIR "${THIRDPARTY_DIR}/zlib-1.3"
    CONFIGURE_COMMAND 
      "${THIRDPARTY_DIR}/zlib-1.3/configure"
      ${CONFIGURE_PREFIX}
  )
  ExternalProject_Add(lib-png-build
    PREFIX "${CMAKE_CURRENT_BINARY_DIR}/libpng"
    DEPENDS zlib
    SOURCE_DIR "${THIRDPARTY_DIR}/libpng-1.6.39"
    CONFIGURE_COMMAND 
      "${THIRDPARTY_DIR}/libpng-1.6.39/configure"
      ${CONFIGURE_PREFIX}
  )
  ExternalProject_Add(sdl2-ttf
    PREFIX "${CMAKE_CURRENT_BINARY_DIR}/sdl2-ttf"
    SOURCE_DIR "${THIRDPARTY_DIR}/SDL2_ttf-2.20.2"
    CONFIGURE_COMMAND 
      "${THIRDPARTY_DIR}/SDL2_ttf-2.20.2/configure"
      ${CONFIGURE_PREFIX}
  )
  ExternalProject_Add(sdl2
    PREFIX "${CMAKE_CURRENT_BINARY_DIR}/sdl2"
    SOURCE_DIR "${THIRDPARTY_DIR}/SDL2-2.0.20"
    CONFIGURE_COMMAND 
      "${THIRDPARTY_DIR}/SDL2-2.0.20/configure"
      ${CONFIGURE_PREFIX}
  )
  
  ExternalProject_Add(sdl2-image
  PREFIX "${CMAKE_CURRENT_BINARY_DIR}/sdl2-image"
  DEPENDS sdl2
  SOURCE_DIR "${THIRDPARTY_DIR}/SDL2_image-2.0.5"
  CONFIGURE_COMMAND 
    "${THIRDPARTY_DIR}/SDL2_image-2.0.5/configure"
    ${CONFIGURE_PREFIX}
  )
endif()

if(SDL2_LIBRARIES STREQUAL "")
  message(STATUS "Setting SDL2 libraries manually")
  set(SDL2_LIBRARIES "SDL2" "SDL2main" "SDL2-2.0")
endif()

# sources
file(GLOB ALDO_SDL_SOURCES
    "src/*.h"
    "src/*.cpp")

# binary
add_executable(${PROJECT_NAME})
if(NOT IS_SELF_CONTAINED)
  add_dependencies(${PROJECT_NAME} lib-png-build zlib sdl2 sdl2-ttf sdl2-image)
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
