# Linux build only. Windows keeps building from InfinityLoader.sln / Deploy/Deploy.vcxproj.
cmake_minimum_required(VERSION 3.28)
project(InfinityLoader C CXX ASM) # ASM: the GAS test patch sites

if(WIN32)
	message(FATAL_ERROR "Build Windows with Deploy/Deploy.vcxproj, not CMake")
endif()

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
add_compile_definitions(__cdecl= __stdcall= __fastcall= __thiscall= __int8=char __int16=short __int32=int "__int64=long long"
	"__forceinline=inline __attribute__((always_inline))")
# MSVC accepts `LuaMode LuaMode();` in a class; GCC calls the type/member name clash an error.
add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Wno-changes-meaning>)

option(IL_COVERAGE "gcov-instrument our modules and the unit tests (pixi run coverage)" OFF)
set(IL_COVERAGE_FLAG $<$<BOOL:${IL_COVERAGE}>:--coverage>)

find_program(PATCHELF patchelf REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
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
	target_link_libraries(${target} PRIVATE dl) # platform_linux.h's LoadLibrary; glibc 2.28 keeps dlopen in libdl
	target_compile_options(${target} PRIVATE ${IL_COVERAGE_FLAG})
	target_link_options(${target} PRIVATE ${IL_COVERAGE_FLAG})
	add_custom_command(TARGET ${target} POST_BUILD
		COMMAND ${PATCHELF} --set-rpath $ORIGIN $<TARGET_FILE:${target}> VERBATIM)
	install(TARGETS ${target} DESTINATION EEex/loader/${subdir})
endfunction()

file(GLOB IL_SRC CONFIGURE_DEPENDS ${IL}/InfinityLoaderCommon/source/InfinityLoaderCommon/*.cpp)
il_module(InfinityLoaderCommon SHARED InfinityLoaderCommon . ${IL_SRC})
target_include_directories(InfinityLoaderCommon PRIVATE ${IL}/InfinityLoaderCommon/headers/InfinityLoaderCommon)
target_compile_definitions(InfinityLoaderCommon PRIVATE INFINITY_LOADER_COMMON_EXPORT)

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
target_link_libraries(InfinityLoaderDLL PRIVATE InfinityLoaderCommon InfinityLoaderUtil LuaProvider52 il_minizip rt) # rt: asmjit's shm_open on glibc 2.28

file(GLOB_RECURSE IL_SRC CONFIGURE_DEPENDS ${IL}/LuaBindingsCore/source/*.cpp)
il_module(LuaBindingsCore SHARED LuaBindingsCore . ${IL_SRC})
target_include_directories(LuaBindingsCore PRIVATE ${IL}/LuaBindingsCore/headers/common ${IL}/LuaBindingsCore/headers/LuaBindingsCore)
target_compile_definitions(LuaBindingsCore PRIVATE SHARED_MEMORY_DLL)
target_link_libraries(LuaBindingsCore PRIVATE InfinityLoaderCommon LuaProvider52)

if(NOT EXISTS ${IL}/EEex-v2.7.3.0/headers/EEex-v2.7.3.0_generated_linux/Baldur_generated.h)
	message(FATAL_ERROR "The Linux bindings are generated, not committed: run `pixi run gen-bindings`")
endif()

set(IL_LBS ${IL}/LuaBindings-Core-Shared-Files)
file(GLOB_RECURSE IL_SRC CONFIGURE_DEPENDS ${IL}/LuaBindings-v2.7.3.0/source/*.cpp ${IL_LBS}/source/*.cpp)
list(FILTER IL_SRC EXCLUDE REGEX "/Generated/") # the MSVC output; Generated_linux is scripts/generate_bindings/generate_linux.sh's
il_module(LuaBindings-v2.7.3.0 SHARED LuaBindings v2.7.3.0 ${IL_SRC} ${IL_LBS}/references/source/engine_reimplementations.cpp)
target_include_directories(LuaBindings-v2.7.3.0 PRIVATE
	${IL}/LuaBindings-v2.7.3.0/headers/LuaBindings-v2.7.3.0_generated_linux
	${IL_LBS}/headers/LuaBindings ${IL_LBS}/headers/LuaBindings_external ${IL_LBS}/references/header/include
	${IL}/LuaBindingsCore/headers/common)
target_compile_definitions(LuaBindings-v2.7.3.0 PRIVATE SHARED_MEMORY_DLL GLEW_NO_GLU)
target_link_libraries(LuaBindings-v2.7.3.0 PRIVATE InfinityLoaderCommon LuaProvider52 LuaBindingsCore)

# Headers only: the game links this SDL statically, and the ImGui backend picks its API by SDL_VERSION_ATLEAST.
FetchContent_Declare(sdl2
	URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-2.0.4.tar.gz
	URL_HASH SHA256=5aa7ca69b2175eb4061be17a258c639254f0b844ee6b68f577a411d9bf392705
	SOURCE_SUBDIR _none)
FetchContent_MakeAvailable(sdl2)

set(IL_EBS ${IL}/EEex-Core-Shared-Files)
file(GLOB_RECURSE IL_SRC CONFIGURE_DEPENDS ${IL}/EEex-v2.7.3.0/source/*.cpp ${IL_EBS}/source/*.cpp ${IL}/lib_source/ImGui/*.cpp)
list(FILTER IL_SRC EXCLUDE REGEX "/Generated/")
list(FILTER IL_SRC EXCLUDE REGEX "imgui_impl_(dx9|win32)\\.cpp$")
il_module(EEex-v2.7.3.0 SHARED EEex v2.7.3.0 ${IL_SRC} ${IL_EBS}/source/profiler_assembly.S)
target_include_directories(EEex-v2.7.3.0 PRIVATE
	${IL}/EEex-v2.7.3.0/headers/EEex-v2.7.3.0_generated_linux
	${IL_EBS}/headers/common ${IL_EBS}/headers/EEex ${IL_EBS}/headers/EEex_external
	${IL}/lib_headers/imgui ${IL}/LuaBindingsCore/headers/common ${sdl2_SOURCE_DIR}/include)
target_compile_definitions(EEex-v2.7.3.0 PRIVATE SHARED_MEMORY_DLL GLEW_NO_GLU)
set_source_files_properties(${IL}/lib_source/ImGui/imgui_impl_sdl2.cpp PROPERTIES COMPILE_OPTIONS "-include;sdl_via_symbols.h")
target_link_libraries(EEex-v2.7.3.0 PRIVATE InfinityLoaderCommon InfinityLoaderUtil LuaBindingsCore LuaProvider52 pthread) # pthread: getStackBase on glibc 2.28

# Compile-only: the generated Linux layouts against the game's (scripts/elf_layout_facts.py writes the asserts).
add_library(layout_v2.7.3.0 OBJECT ${IL}/tests/unit/layout_v2.7.3.0.cpp)
target_include_directories(layout_v2.7.3.0 PRIVATE ${IL_COMMON_INCLUDES}
	${IL}/LuaBindings-v2.7.3.0/headers/LuaBindings-v2.7.3.0_generated_linux ${IL_LBS}/headers/LuaBindings_external
	${IL}/LuaBindingsCore/headers/common)
target_compile_definitions(layout_v2.7.3.0 PRIVATE GLEW_NO_GLU)
target_compile_options(layout_v2.7.3.0 PRIVATE -Wno-invalid-offsetof)

#########
# Tests #
#########

enable_testing()
# The checker must reject a binary that NEEDs non-glibc libraries (cmake NEEDs libcurl, libstdc++, ...).
add_test(NAME check_deps_rejects_foreign COMMAND bash -c
	"d=$(mktemp -d) && cp \"$0\" \"$d\" && bash \"$1\" \"$d\"; r=$?; rm -rf \"$d\"; exit $r"
	${CMAKE_COMMAND} ${IL}/scripts/check_linux_deps.sh)
set_tests_properties(check_deps_rejects_foreign PROPERTIES WILL_FAIL TRUE)
add_test(NAME release_selftest COMMAND Python3::Interpreter ${IL}/scripts/release.py selftest)

# The stand-in targets and unit tests run_e2e.py runs (tests/build_targets.py on Windows), all in build/test.
function(il_test_exe target)
	add_executable(${target} ${ARGN})
	set_target_properties(${target} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/test)
	add_custom_command(TARGET ${target} POST_BUILD
		COMMAND ${PATCHELF} --set-rpath $ORIGIN $<TARGET_FILE:${target}> VERBATIM)
endfunction()

# PIE like the games; -z notext: the .text markers hold pointers (il_target.c IL_TEXT).
il_test_exe(il_target ${IL}/tests/il_target.c ${IL}/tests/il_patch_site.S ${IL}/tests/il_log_site.S)
target_link_options(il_target PRIVATE -Wl,-z,notext)

FetchContent_Declare(lua52 # the version LuaProvider52's struct copies match
	URL https://www.lua.org/ftp/lua-5.2.4.tar.gz
	URL_HASH SHA256=b9e2e4aad6789b3b63a056d442f7b39f0ecfca3ae0f1fc0ae4e9614401b69f4b
	SOURCE_SUBDIR _none)
FetchContent_MakeAvailable(lua52)
file(GLOB IL_LUA52_SOURCES ${lua52_SOURCE_DIR}/src/*.c)
list(FILTER IL_LUA52_SOURCES EXCLUDE REGEX "/luac?\\.c$")
il_test_exe(il_target_lua52 ${IL}/tests/il_target_lua52.c ${IL}/tests/il_patch_site.S ${IL_LUA52_SOURCES})
target_include_directories(il_target_lua52 PRIVATE ${lua52_SOURCE_DIR}/src)
target_compile_definitions(il_target_lua52 PRIVATE LUA_COMPAT_ALL LUA_USE_LINUX) # like Lua's own makefile
target_link_options(il_target_lua52 PRIVATE -Wl,-z,notext)
target_link_libraries(il_target_lua52 PRIVATE m dl)

foreach(test platform ini ini_util assembly_writer) # loader_test pins the Windows launch code
	il_test_exe(unit_${test} ${IL}/tests/unit/${test}_test.cpp)
	target_include_directories(unit_${test} PRIVATE ${IL_COMMON_INCLUDES} ${IL}/tests/unit
		${IL}/InfinityLoaderDLL/source/InfinityLoaderDLL ${IL}/InfinityLoaderDLL/headers/InfinityLoaderDLL)
	target_compile_definitions(unit_${test} PRIVATE SHARED_MEMORY_DLL_HOST)
	target_link_libraries(unit_${test} PRIVATE dl) # glibc 2.28 keeps dlopen in libdl
	target_compile_options(unit_${test} PRIVATE ${IL_COVERAGE_FLAG})
	target_link_options(unit_${test} PRIVATE ${IL_COVERAGE_FLAG})
endforeach()
target_link_libraries(unit_ini PRIVATE InfinityLoaderCommon)
target_link_libraries(unit_ini_util PRIVATE InfinityLoaderCommon InfinityLoaderUtil)
target_link_libraries(unit_assembly_writer PRIVATE InfinityLoaderCommon)

# One table, scenarios and units, with the xfail handling, like on Windows.
add_test(NAME e2e COMMAND Python3::Interpreter ${IL}/tests/run_e2e.py ${CMAKE_INSTALL_PREFIX}/EEex/loader ${CMAKE_BINARY_DIR}/test)
