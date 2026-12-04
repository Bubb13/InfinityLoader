# Linux build only. Windows keeps building from InfinityLoader.sln / Deploy/Deploy.vcxproj.
cmake_minimum_required(VERSION 3.28)
project(InfinityLoader C CXX)

if(WIN32)
	message(FATAL_ERROR "Build Windows with Deploy/Deploy.vcxproj, not CMake")
endif()

# Targets that don't compile on Linux yet; drop names as Phases 2-4 port them.
set(IL_UNPORTED
	InfinityLoaderCommon LuaProvider52 LuaJITProvider InfinityLoaderUtil InfinityLoader
	InfinityLoaderDLL LuaBindingsCore LuaBindings-v2.7.3.0 EEex-v2.7.3.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF) # no C++20 modules here
set(CMAKE_C_STANDARD 17)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_C_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
set(CMAKE_SKIP_RPATH ON) # patchelf sets $ORIGIN; the conda gcc specs inject an env rpath otherwise
# MSVC keywords: `unsigned __int16` needs macros, and pointers.h is included before any shared header.
add_compile_definitions(__cdecl= __stdcall= __fastcall= __int8=char __int16=short __int32=int "__int64=long long")
# MSVC accepts `LuaMode LuaMode();` in a class; GCC calls the type/member name clash an error.
add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Wno-changes-meaning>)

find_program(PATCHELF patchelf REQUIRED)
set(IL ${CMAKE_SOURCE_DIR})
set(IL_COMMON_INCLUDES ${IL}/InfinityLoaderCommon/headers/common ${IL}/InfinityLoaderCommon/source/common)

##################
# zlib + minizip #
##################

include(FetchContent)
FetchContent_Declare(zlib
	URL https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz
	URL_HASH SHA256=9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23
	SOURCE_SUBDIR _none) # download only, don't run zlib's own CMakeLists
FetchContent_MakeAvailable(zlib)

set(IL_ZLIB_SOURCES adler32.c compress.c crc32.c deflate.c gzclose.c gzlib.c gzread.c gzwrite.c
	infback.c inffast.c inflate.c inftrees.c trees.c uncompr.c zutil.c)
list(TRANSFORM IL_ZLIB_SOURCES PREPEND ${zlib_SOURCE_DIR}/)
add_library(il_zlib STATIC ${IL_ZLIB_SOURCES})
target_include_directories(il_zlib PUBLIC ${zlib_SOURCE_DIR})
target_compile_definitions(il_zlib PUBLIC Z_HAVE_UNISTD_H) # what zlib's configure would set

add_library(il_minizip STATIC ${zlib_SOURCE_DIR}/contrib/minizip/unzip.c ${zlib_SOURCE_DIR}/contrib/minizip/ioapi.c)
target_include_directories(il_minizip PUBLIC ${zlib_SOURCE_DIR}/contrib/minizip)
target_link_libraries(il_minizip PUBLIC il_zlib)

##########
# LuaJIT #
##########

# LuaJIT's make builds in-tree, so build a copy.
set(IL_LUAJIT ${CMAKE_BINARY_DIR}/LuaJIT)
file(GLOB_RECURSE IL_LUAJIT_SOURCES CONFIGURE_DEPENDS ${IL}/LuaJIT/src/*)
add_custom_command(
	OUTPUT ${IL_LUAJIT}/src/libluajit.so
	COMMAND ${CMAKE_COMMAND} -E copy_directory ${IL}/LuaJIT ${IL_LUAJIT}
	COMMAND make -C ${IL_LUAJIT}/src -j libluajit.so CC=${CMAKE_C_COMPILER} TARGET_STRIP=${CMAKE_STRIP}
	COMMAND ${PATCHELF} --set-rpath $ORIGIN ${IL_LUAJIT}/src/libluajit.so
	DEPENDS ${IL_LUAJIT_SOURCES}
	VERBATIM)
add_custom_target(luajit ALL DEPENDS ${IL_LUAJIT}/src/libluajit.so)
install(FILES ${IL_LUAJIT}/src/libluajit.so DESTINATION EEex/loader/LuaJIT RENAME libluajit-5.1.so.2)

###########
# Modules #
###########

# il_module(<target> <SHARED|EXECUTABLE> <output name> <stage subdir> <sources...>)
function(il_module target type output subdir)
	if(type STREQUAL "EXECUTABLE")
		add_executable(${target} ${ARGN})
	else()
		add_library(${target} SHARED ${ARGN})
	endif()
	set_target_properties(${target} PROPERTIES
		OUTPUT_NAME ${output}
		LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/${target}
		RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/${target})
	target_include_directories(${target} PRIVATE ${IL_COMMON_INCLUDES})
	# Static libstdc++ so our copy never interposes on the game's; libgcc_s stays shared (the game loads it).
	target_link_options(${target} PRIVATE -static-libstdc++ -Wl,--exclude-libs,ALL -Wl,-z,defs)
	add_custom_command(TARGET ${target} POST_BUILD
		COMMAND ${PATCHELF} --set-rpath $ORIGIN $<TARGET_FILE:${target}> VERBATIM)
	install(TARGETS ${target} OPTIONAL DESTINATION EEex/loader/${subdir})
endfunction()

file(GLOB IL_SRC CONFIGURE_DEPENDS ${IL}/InfinityLoaderCommon/source/InfinityLoaderCommon/*.cpp)
il_module(InfinityLoaderCommon SHARED InfinityLoaderCommon . ${IL_SRC})
target_include_directories(InfinityLoaderCommon PRIVATE ${IL}/InfinityLoaderCommon/headers/InfinityLoaderCommon)
target_compile_definitions(InfinityLoaderCommon PRIVATE INFINITY_LOADER_COMMON_EXPORT)
target_link_libraries(InfinityLoaderCommon PRIVATE dl)

foreach(provider LuaProvider52 LuaJITProvider)
	file(GLOB_RECURSE IL_SRC CONFIGURE_DEPENDS ${IL}/${provider}/source/*.cpp)
	string(REPLACE "Provider" "" subdir ${provider}) # Lua52 / LuaJIT
	il_module(${provider} SHARED LuaProvider ${subdir} ${IL_SRC})
	target_include_directories(${provider} PRIVATE ${IL}/${provider}/header/include ${IL}/${provider}/header/${provider})
	target_compile_definitions(${provider} PRIVATE LUA_PROVIDER_EXPORT SHARED_MEMORY_DLL)
	# lua.h redeclares the exported LUA_* globals with __declspec(dllexport); lua_provider_api_core.h exports them.
	# An option, not a definition: CMake drops function-style definitions.
	target_compile_options(${provider} PRIVATE -masm=intel "-D__declspec(x)=")
	target_link_libraries(${provider} PRIVATE InfinityLoaderCommon)
endforeach()

file(GLOB_RECURSE IL_SRC CONFIGURE_DEPENDS ${IL}/InfinityLoaderUtil/source/*.cpp)
il_module(InfinityLoaderUtil SHARED InfinityLoaderUtil . ${IL_SRC})
target_compile_definitions(InfinityLoaderUtil PRIVATE INFINITYLOADERUTIL_EXPORTS)
target_link_libraries(InfinityLoaderUtil PRIVATE InfinityLoaderCommon LuaProvider52)

file(GLOB_RECURSE IL_SRC CONFIGURE_DEPENDS ${IL}/InfinityLoader/source/*.cpp)
il_module(InfinityLoader EXECUTABLE InfinityLoader . ${IL_SRC})
target_include_directories(InfinityLoader PRIVATE ${IL}/InfinityLoader/headers/InfinityLoader)
target_link_libraries(InfinityLoader PRIVATE InfinityLoaderCommon InfinityLoaderUtil)

file(GLOB_RECURSE IL_SRC CONFIGURE_DEPENDS
	${IL}/InfinityLoaderDLL/source/*.cpp ${IL}/InfinityLoaderDLL/asmjit/*.cpp ${IL}/InfinityLoaderDLL/asmtk/*.cpp)
il_module(InfinityLoaderDLL SHARED InfinityLoaderDLL . ${IL_SRC})
target_include_directories(InfinityLoaderDLL PRIVATE ${IL}/InfinityLoaderDLL ${IL}/InfinityLoaderDLL/headers/InfinityLoaderDLL)
target_compile_definitions(InfinityLoaderDLL PRIVATE SHARED_MEMORY_DLL_HOST ASMJIT_STATIC ASMTK_STATIC)
target_link_libraries(InfinityLoaderDLL PRIVATE InfinityLoaderCommon InfinityLoaderUtil LuaProvider52 il_minizip)

file(GLOB_RECURSE IL_SRC CONFIGURE_DEPENDS ${IL}/LuaBindingsCore/source/*.cpp)
il_module(LuaBindingsCore SHARED LuaBindingsCore . ${IL_SRC})
target_include_directories(LuaBindingsCore PRIVATE ${IL}/LuaBindingsCore/headers/common ${IL}/LuaBindingsCore/headers/LuaBindingsCore)
target_compile_definitions(LuaBindingsCore PRIVATE SHARED_MEMORY_DLL)
target_link_libraries(LuaBindingsCore PRIVATE InfinityLoaderCommon LuaProvider52)

set(IL_LBS ${IL}/LuaBindings-Core-Shared-Files)
file(GLOB_RECURSE IL_SRC CONFIGURE_DEPENDS ${IL}/LuaBindings-v2.7.3.0/source/*.cpp ${IL_LBS}/source/*.cpp)
il_module(LuaBindings-v2.7.3.0 SHARED LuaBindings v2.7.3.0 ${IL_SRC} ${IL_LBS}/references/source/engine_reimplementations.cpp)
target_include_directories(LuaBindings-v2.7.3.0 PRIVATE
	${IL}/LuaBindings-v2.7.3.0/headers/LuaBindings-v2.7.3.0_generated
	${IL_LBS}/headers/LuaBindings ${IL_LBS}/headers/LuaBindings_external ${IL_LBS}/references/header/include
	${IL}/LuaBindingsCore/headers/common)
target_compile_definitions(LuaBindings-v2.7.3.0 PRIVATE SHARED_MEMORY_DLL)
target_link_libraries(LuaBindings-v2.7.3.0 PRIVATE InfinityLoaderCommon LuaProvider52 LuaBindingsCore)

set(IL_EBS ${IL}/EEex-Core-Shared-Files)
file(GLOB_RECURSE IL_SRC CONFIGURE_DEPENDS ${IL}/EEex-v2.7.3.0/source/*.cpp ${IL_EBS}/source/*.cpp ${IL}/lib_source/ImGui/*.cpp)
list(FILTER IL_SRC EXCLUDE REGEX "imgui_impl_(dx9|win32)\\.cpp$") # Linux backends come in Phase 4
il_module(EEex-v2.7.3.0 SHARED EEex v2.7.3.0 ${IL_SRC})
target_include_directories(EEex-v2.7.3.0 PRIVATE
	${IL}/EEex-v2.7.3.0/headers/EEex-v2.7.3.0_generated
	${IL_EBS}/headers/common ${IL_EBS}/headers/EEex ${IL_EBS}/headers/EEex_external
	${IL}/lib_headers/imgui ${IL}/LuaBindingsCore/headers/common)
target_compile_definitions(EEex-v2.7.3.0 PRIVATE SHARED_MEMORY_DLL)
target_link_libraries(EEex-v2.7.3.0 PRIVATE InfinityLoaderCommon InfinityLoaderUtil LuaBindingsCore LuaProvider52 dl)

set_target_properties(${IL_UNPORTED} PROPERTIES EXCLUDE_FROM_ALL ON)

#########
# Tests #
#########

enable_testing()
# The checker must reject a binary that NEEDs non-glibc libraries (cmake NEEDs libcurl, libstdc++, ...).
add_test(NAME check_deps_rejects_foreign COMMAND bash -c
	"d=$(mktemp -d) && cp \"$0\" \"$d\" && bash \"$1\" \"$d\"; r=$?; rm -rf \"$d\"; exit $r"
	${CMAKE_COMMAND} ${IL}/scripts/check_linux_deps.sh)
set_tests_properties(check_deps_rejects_foreign PROPERTIES WILL_FAIL TRUE)

# The Win32 stand-ins in platform_linux.h; on Windows build_targets.py builds the same file against the real Win32.
add_executable(unit_platform ${IL}/tests/unit/platform_test.cpp)
target_include_directories(unit_platform PRIVATE ${IL_COMMON_INCLUDES} ${IL}/tests/unit)
target_link_libraries(unit_platform PRIVATE dl) # glibc 2.28 keeps dlopen in libdl
add_test(NAME unit_platform COMMAND unit_platform)
