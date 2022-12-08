cmake_minimum_required(VERSION 3.16)
#set(CMAKE_TOOLCHAIN_FILE C:/workspace/workprojects/vcpkg/scripts/buildsystems/vcpkg.cmake CACHE STRING "Vcpkg toolchain file")
project(AldoExtract LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(BUILD_SHARED_LIBS ON)
set(CMAKE_SKIP_RPATH OFF)

cmake_policy(PUSH)
cmake_policy(SET CMP0077 NEW)

set(CMAKE_DEBUG_POSTFIX "d")
set(CMAKE_RELWITHDEBINFO_POSTFIX "")
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS "ON")

find_package(ZLIB REQUIRED)
find_package(PNG REQUIRED)
find_package(SDL2 REQUIRED)
find_package(OpenGL REQUIRED)

add_definitions(-DDEBUG_BUILD) # debug build as long as its in this non functional crappy state

# sources
file(GLOB ALDO_EXTRACT_SOURCES
    "src/*.h"
    "src/readAldo.cpp"
	  "src/*.c")
file(GLOB ALDO_SDL_SOURCES
    "src/*.h"
    "src/*.cpp")
# list(FILTER ALDO_SDL_SOURCES EXCLUDE REGEX ".*readAldo\\.cpp$")
    
# binary
add_executable(${PROJECT_NAME})
add_executable(AldoSdl)

target_sources(${PROJECT_NAME} PRIVATE ${ALDO_EXTRACT_SOURCES})
target_sources(AldoSdl PRIVATE ${ALDO_SDL_SOURCES})

target_include_directories(${PROJECT_NAME} PUBLIC ".")
target_include_directories(${PROJECT_NAME} PUBLIC ${PNG_PNG_INCLUDE_DIR})

target_include_directories(AldoSdl PUBLIC ".")
target_include_directories(AldoSdl PUBLIC ${PNG_PNG_INCLUDE_DIR})
target_include_directories(AldoSdl PUBLIC ${SDL2_INCLUDE_DIRS})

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

target_link_libraries(${PROJECT_NAME} ${PNG_LIBRARY_RELEASE} ${ZLIB_LIBRARY_RELEASE})
target_link_libraries(AldoSdl ${SDL2_LIBRARIES} SDL2_image GL GLU SDL2_ttf ${PNG_LIBRARY_RELEASE} ${ZLIB_LIBRARY_RELEASE})

# installation
install(TARGETS ${PROJECT_NAME} DESTINATION bin)
install(TARGETS AldoSdl DESTINATION bin)

cmake_policy(POP)
