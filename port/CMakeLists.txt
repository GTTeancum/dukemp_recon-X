cmake_minimum_required(VERSION 3.22)
project(dukemp LANGUAGES C CXX)
# The port of Duke Nukem: Manhattan Project: src/ as it is, with a layer on SDL3. docs/ARCHITECTURE.md; how to build: docs/BUILD.md
get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
option(DUKEMP_XBOX_CORE_ONLY "Build selected source modules as NXDK COFF archives, not a game executable" OFF)
option(DUKEMP_XBOX_SOURCE_TEXTURE_CACHE "Enable verified source-owned Xbox texture cache pressure candidate" OFF)
set(DUKEMP_XBOX_SOURCE_CACHE_RESERVE_PAGES "1024" CACHE STRING "Actual source texture cache free-page target")
if(DUKEMP_XBOX_SOURCE_TEXTURE_CACHE AND NOT DUKEMP_XBOX_CORE_ONLY)
    message(FATAL_ERROR "Source texture cache is an Xbox core-only option")
endif()
if(DUKEMP_XBOX_SOURCE_TEXTURE_CACHE AND NOT DUKEMP_XBOX_SOURCE_CACHE_RESERVE_PAGES MATCHES "^(512|768|1024)$")
    message(FATAL_ERROR "Use a qualified reserve candidate: 512, 768 or 1024")
endif()

option(DUKEMP_XBOX_GRANNY_NOEXCEPT "Select audited closed-world Granny allocation/error adaptation for Xbox" OFF)
option(DUKEMP_GRANNY_ALLOC_TEST "Test-only Granny allocator instrumentation; do not link into production" OFF)
if(DUKEMP_XBOX_GRANNY_NOEXCEPT AND NOT DUKEMP_XBOX_CORE_ONLY)
    message(FATAL_ERROR "Granny no-exceptions adaptation is only for native Xbox")
endif()
if(DUKEMP_XBOX_CORE_ONLY)
    if(NOT CMAKE_C_COMPILER_TARGET STREQUAL "i386-pc-win32" OR NOT CMAKE_CXX_COMPILER_TARGET STREQUAL "i386-pc-win32")
        message(FATAL_ERROR "Xbox core requires the i386-pc-win32 Clang toolchain")
    endif()
    foreach(path DUKEMP_NXDK_DIR DUKEMP_BINUTILS DUKEMP_NXDK_COFF_OBJCOPY)
        if(NOT EXISTS "${${path}}")
            message(FATAL_ERROR "Missing Xbox core toolchain component: ${path}")
        endif()
    endforeach()
    set(DUKEMP_FFC_DIR "" CACHE PATH "Pinned external MIT ffc.h v26.12.01 checkout")
    if(NOT EXISTS "${DUKEMP_FFC_DIR}/ffc.h" OR NOT EXISTS "${DUKEMP_FFC_DIR}/LICENSE-MIT")
        message(FATAL_ERROR "Xbox core requires the pinned external MIT ffc.h checkout")
    endif()
    file(SHA256 "${DUKEMP_FFC_DIR}/ffc.h" DUKEMP_FFC_SHA256)
    if(NOT DUKEMP_FFC_SHA256 STREQUAL "efadfb5acdd4c25132ed371f95e933bd4a951f092adf0db3b7a355055ebc669c")
        message(FATAL_ERROR "Unexpected ffc.h bytes")
    endif()
    set(DUKEMP_ISOLATE_ENV ${CMAKE_COMMAND} -E env "DUKEMP_NXDK_COFF_OBJCOPY=${DUKEMP_NXDK_COFF_OBJCOPY}")
endif()
if(NOT DUKEMP_XBOX_CORE_ONLY)
set(DUKEMP_SDL_ANDROID "" CACHE PATH "Android: unpacked SDL3-*.aar of the official package SDL3-devel-*-android.zip")
if(DUKEMP_SDL_ANDROID)
    set(modules "${DUKEMP_SDL_ANDROID}/prefab/modules")
    add_library(SDL3::SDL3 SHARED IMPORTED)
    set_target_properties(SDL3::SDL3 PROPERTIES IMPORTED_LOCATION "${modules}/SDL3-shared/libs/android.${ANDROID_ABI}/libSDL3.so"
        INTERFACE_INCLUDE_DIRECTORIES "${modules}/SDL3-Headers/include")
else()
    find_package(SDL3 REQUIRED CONFIG)
endif()
set(DUKEMP_XIPH "D:/Prog/icytower_rerecon/third_party" CACHE PATH "Folder with the sources libogg-1.1.3 and libvorbis-1.2.0 (BSD licence)")
set(OGG "${DUKEMP_XIPH}/libogg-1.1.3")
set(VORBIS "${DUKEMP_XIPH}/libvorbis-1.2.0")
if(NOT EXISTS "${OGG}/src/framing.c" OR NOT EXISTS "${VORBIS}/lib/vorbisfile.c")
    message(FATAL_ERROR "DUKEMP_XIPH: no libogg-1.1.3 and libvorbis-1.2.0 in ${DUKEMP_XIPH}")
endif()
file(GLOB XIPH "${OGG}/src/*.c" "${VORBIS}/lib/*.c")
list(FILTER XIPH EXCLUDE REGEX "/(psytune|barkmel|tone|vorbisenc)\\.c$")
file(WRITE "${CMAKE_BINARY_DIR}/xiph/ogg/config_types.h" "#include <stdint.h>\ntypedef int16_t ogg_int16_t;\ntypedef uint16_t ogg_uint16_t;\ntypedef int32_t ogg_int32_t;\ntypedef uint32_t ogg_uint32_t;\ntypedef int64_t ogg_int64_t;\n")  # made by its configure
add_library(xiph STATIC ${XIPH})
target_include_directories(xiph PUBLIC "${CMAKE_BINARY_DIR}/xiph" "${OGG}/include" "${VORBIS}/include")
target_compile_options(xiph PRIVATE -w -O3 -ffast-math)  # as its own configure asks for
set_source_files_properties(platform/sdl_sound.cpp PROPERTIES COMPILE_OPTIONS "-O3;-ffast-math")
endif()
set(PY ${Python3_EXECUTABLE} -I)
set(OVERLAY "${CMAKE_BINARY_DIR}/overlay")
if(ANDROID)  # the program is a library there: without this all its own calls and variables go through the table for other libraries
    set(CMAKE_C_VISIBILITY_PRESET hidden)
    set(CMAKE_CXX_VISIBILITY_PRESET hidden)
    get_filename_component(DUKEMP_BINUTILS "${CMAKE_CXX_COMPILER}" DIRECTORY)
else()
    set(DUKEMP_BINUTILS "C:/msys64/mingw64/bin" CACHE PATH "Folder with nm, ar and objcopy for the target")
endif()

# Changed copies of some files of src/ (tools/overlay.py); the compiler sees them in the place of the originals.
if(DUKEMP_SANITIZE)  # only the programs for tests, tests/sanitize/toolchain.cmake and toolchain-linux.cmake
    set(EXTRA "${DUKEMP_SANITIZE}")
endif()
if(DUKEMP_XBOX_GRANNY_NOEXCEPT)
    list(APPEND EXTRA --xbox-granny-noexcept)
endif()
if(DUKEMP_GRANNY_ALLOC_TEST)
    list(APPEND EXTRA --granny-alloc-test)
endif()
if(DUKEMP_XBOX_CORE_ONLY)
    list(APPEND EXTRA "${ROOT}/port/xbox_runtime_overlay.json")
    list(APPEND EXTRA "${ROOT}/port/xbox_texture_overlay.json")
    list(APPEND EXTRA --xbox-gl1 "${ROOT}/port/xbox_gl1_ui_overlay.json")
    if(DUKEMP_XBOX_SOURCE_TEXTURE_CACHE)
        list(APPEND EXTRA "${ROOT}/port/xbox_source_texture_cache_overlay.json")
    endif()

endif()
if(DUKEMP_XBOX_CORE_ONLY AND "gl" IN_LIST DUKEMP_MODULES)
    set(DUKEMP_PBGL_DIR "" CACHE PATH "Pinned external PBGL checkout")
    if(NOT EXISTS "${DUKEMP_PBGL_DIR}/include/GL/gl.h" OR NOT EXISTS "${DUKEMP_PBGL_DIR}/include/pbgl.h")
        message(FATAL_ERROR "Native original GL module needs pinned external PBGL headers")
    endif()
    execute_process(COMMAND git -C "${DUKEMP_PBGL_DIR}" rev-parse HEAD OUTPUT_VARIABLE PBGL_HEAD OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
    if(NOT PBGL_HEAD STREQUAL "017ab17c4530bf3e2ad446a50de9b18ea6011548")
        message(FATAL_ERROR "Unexpected PBGL checkout")
    endif()
endif()
execute_process(COMMAND ${PY} "${ROOT}/port/tools/overlay.py" "${OVERLAY}" ${EXTRA} COMMAND_ERROR_IS_FATAL ANY)
file(GLOB FUNCTIONS CONFIGURE_DEPENDS functions/*.cpp)  # a new one can change a file that had no copy before
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ROOT}/port/xbox_source_texture_cache_overlay.json" "${ROOT}/port/include/xbox_source_texture_reclaim.inc" "${ROOT}/port/xbox_texture_overlay.json" "${ROOT}/port/xbox_gl1_ui_overlay.json" "${ROOT}/port/xbox_runtime_overlay.json" "${ROOT}/port/overlay.json" "${ROOT}/port/drafts.json" ${FUNCTIONS})
add_custom_target(overlay COMMAND ${PY} "${ROOT}/port/tools/overlay.py" "${OVERLAY}" ${EXTRA} BYPRODUCTS "${OVERLAY}/overlay.yaml" "${OVERLAY}/headers.stamp" VERBATIM)

add_library(engine-flags INTERFACE)
target_compile_options(engine-flags INTERFACE
    -fms-extensions -ivfsoverlay "${OVERLAY}/overlay.yaml"
    "$<$<COMPILE_LANGUAGE:C>:$<IF:$<BOOL:${DUKEMP_XBOX_CORE_ONLY}>,-std=gnu11,-std=gnu89>>"  # only the Bink decoder in granny.dll
    "$<$<COMPILE_LANGUAGE:CXX>:-std=gnu++98;-nostdinc++;SHELL:-include '${ROOT}/port/include/prelude.h';-fno-rtti;-fno-threadsafe-statics;-fno-use-cxa-atexit>"
    # Only granny.dll was compiled with exceptions, and only its operator new may give 0
    "$<$<COMPILE_LANGUAGE:CXX>:$<IF:$<BOOL:$<TARGET_PROPERTY:EXCEPTIONS>>,-fexceptions;-fcheck-new,-fno-exceptions>>"
    # What Visual C++ 6 promised and a compiler of today does not:
    -fsigned-char -fwrapv -fno-strict-aliasing -fno-delete-null-pointer-checks -fno-strict-return -ffp-contract=off -fno-strict-enums
    -Wno-everything -Werror=return-type-c-linkage)
# The original reads some local variables that nobody has set, and there it does no harm. A compiler of today may take such a value for whatever suits it, and
# what is computed from it as well: a thing that spawner_entity_e throws out fell to the ground at once. So they are 0, the same on every device.
# Not the big ones, which are room for something that is then written: to clear them as well takes 12 to 16% more time on a 32-bit ARM, this no more than 2%.
# Not for MemorySanitizer, which looks for them.
if(NOT DUKEMP_SAN STREQUAL "memory")
    target_compile_options(engine-flags INTERFACE -ftrivial-auto-var-init=zero)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 16)  # which wants to hear that it is meant
        target_compile_options(engine-flags INTERFACE -enable-trivial-auto-var-init-zero-knowing-it-will-be-removed-from-clang)
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 18)  # the older ones do not know a limit
        target_compile_options(engine-flags INTERFACE -ftrivial-auto-var-init-max-size=64)
    endif()
endif()
if(ANDROID)  # the NDK asks for a frame pointer and a guard in every function with a vector on its stack: 6% of the engine's time on ARMv7. The guard stays where text is
    target_compile_options(engine-flags INTERFACE -fomit-frame-pointer -momit-leaf-frame-pointer -fstack-protector)
endif()
target_include_directories(engine-flags INTERFACE "${ROOT}/port/include" "${ROOT}/port/platform" $<$<AND:$<NOT:$<PLATFORM_ID:Windows>>,$<NOT:$<BOOL:${DUKEMP_XBOX_CORE_ONLY}>>>:${ROOT}/port/include/posix> $<$<PLATFORM_ID:Darwin>:${ROOT}/port/include/macos> "${ROOT}/src" "${ROOT}/src/include")

if(DUKEMP_XBOX_CORE_ONLY)
    target_compile_definitions(engine-flags INTERFACE DUKEMP_XBOX=1)
    if(DUKEMP_XBOX_SOURCE_TEXTURE_CACHE)
        target_compile_definitions(engine-flags INTERFACE
            DUKEMP_XBOX_SOURCE_CACHE_MEASURE=1 DUKEMP_XBOX_SOURCE_CACHE_TOUCH=1
            DUKEMP_XBOX_SOURCE_CACHE_EVICT=1
            DUKEMP_XBOX_SOURCE_CACHE_RESERVE_PAGES=${DUKEMP_XBOX_SOURCE_CACHE_RESERVE_PAGES}u)
    endif()

    target_compile_options(engine-flags INTERFACE -fno-addrsig)
    target_include_directories(engine-flags BEFORE INTERFACE "${ROOT}/port/include/xbox")
endif()

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ROOT}/config/link.json" "${ROOT}/config/units_granny.json" "${ROOT}/port/replaced.txt" "${ROOT}/port/tools/modules.py")
set(DUKEMP_UNITS_COMMAND units)
if(DUKEMP_XBOX_CORE_ONLY)
    set(DUKEMP_UNITS_COMMAND units-xbox)
endif()
execute_process(COMMAND ${PY} "${ROOT}/port/tools/modules.py" ${DUKEMP_UNITS_COMMAND} OUTPUT_VARIABLE UNITS COMMAND_ERROR_IS_FATAL ANY)
string(REGEX MATCHALL "[^\r\n]+" UNITS "${UNITS}")
set(DUKEMP_MODULES "" CACHE STRING "Only these modules (empty: all)")
if(DUKEMP_XBOX_CORE_ONLY AND NOT DUKEMP_MODULES)
    set(DUKEMP_MODULES p3shared)
endif()
set(MODULES "")
foreach(line ${UNITS})
    # a line is "module;unit": the list splits it into two elements
    if(NOT DEFINED module)
        set(module ${line})
        continue()
    endif()
    if(NOT DUKEMP_MODULES OR module IN_LIST DUKEMP_MODULES)
        list(APPEND SOURCES_${module} "${ROOT}/${line}")
        list(APPEND MODULES ${module})
        set_property(SOURCE "${ROOT}/${line}" APPEND PROPERTY OBJECT_DEPENDS "${OVERLAY}/headers.stamp")
        if(DUKEMP_XBOX_CORE_ONLY)
            # Generic COFF Ninja dependency scanning misses the forced prelude;
            # declare it expressly rather than silently retaining stale CRT aliases.
            set_property(SOURCE "${ROOT}/${line}" APPEND PROPERTY OBJECT_DEPENDS
                "${ROOT}/port/include/prelude.h" "${ROOT}/port/platform/xbox_numeric.h" "${ROOT}/port/platform/xbox_calendar.h")
        endif()
        if(EXISTS "${OVERLAY}/files/${line}")
            set_property(SOURCE "${ROOT}/${line}" APPEND PROPERTY OBJECT_DEPENDS "${OVERLAY}/files/${line}")
        endif()
    endif()
    unset(module)
endforeach()
list(REMOVE_DUPLICATES MODULES)
if(DUKEMP_XBOX_CORE_ONLY)
    foreach(m ${DUKEMP_MODULES})
        if(NOT m IN_LIST MODULES)
            message(FATAL_ERROR "Unknown Xbox core module: ${m}")
        endif()
    endforeach()
    if(NOT MODULES OR (duke_base IN_LIST MODULES AND NOT pmd IN_LIST MODULES))
        message(FATAL_ERROR "Selected Xbox core modules have unmet dependencies")
    endif()
    if((granny IN_LIST MODULES OR skmod IN_LIST MODULES) AND NOT DUKEMP_XBOX_GRANNY_NOEXCEPT)
        message(FATAL_ERROR "Granny allocation/error adaptation requires explicit qualification opt-in")
    endif()
    if(skmod IN_LIST MODULES AND NOT granny IN_LIST MODULES)
        message(FATAL_ERROR "skmod requires granny")
    endif()
endif()

# Linked with the import library of another module (config/link.json, and the imports of skmod.dll)
set(NEEDS_duke_base pmd)
set(NEEDS_skmod granny)
set(ARCHIVES "")
foreach(m ${MODULES})
    add_library(${m}-objects OBJECT ${SOURCES_${m}})
    target_link_libraries(${m}-objects PRIVATE engine-flags)
    if(DUKEMP_XBOX_CORE_ONLY AND m STREQUAL "gl")
        target_include_directories(gl-objects PRIVATE "${DUKEMP_PBGL_DIR}/include")
        target_compile_options(gl-objects PRIVATE "SHELL:-include '${ROOT}/port/include/xbox_gl_types.h'")
    endif()
    if(DUKEMP_XBOX_CORE_ONLY AND m STREQUAL "granny")
        target_compile_options(granny-objects PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:-fcheck-new;-Werror=pointer-to-int-cast;-Werror=int-to-pointer-cast;-Werror=void-pointer-to-int-cast>")
    endif()
    add_dependencies(${m}-objects overlay)
    if(m MATCHES "^(prism3d|input|loaders)$")  # built with /Op (docs/toolchain.md)
        target_compile_definitions(${m}-objects PRIVATE DUKEMP_OP)
    endif()
    set(libs "")
    if(NEEDS_${m})
        set(libs "${CMAKE_BINARY_DIR}/modules/${NEEDS_${m}}.a")
    endif()
    file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/modules/${m}.txt" CONTENT "$<JOIN:$<TARGET_OBJECTS:${m}-objects>,\n>\n")
    add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/modules/${m}.a"
        COMMAND ${DUKEMP_ISOLATE_ENV} ${PY} "${ROOT}/port/tools/modules.py" isolate ${m} "${CMAKE_BINARY_DIR}/modules/${m}.a" "${DUKEMP_BINUTILS}" ${libs} < "${CMAKE_BINARY_DIR}/modules/${m}.txt"
        DEPENDS $<TARGET_OBJECTS:${m}-objects> "${CMAKE_BINARY_DIR}/modules/${m}.txt" ${libs} "${ROOT}/port/tools/modules.py")
    list(APPEND ARCHIVES "${CMAKE_BINARY_DIR}/modules/${m}.a")
endforeach()
add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/modules_table.cpp"
    COMMAND ${PY} "${ROOT}/port/tools/modules.py" table "${CMAKE_BINARY_DIR}/modules_table.cpp" "${DUKEMP_BINUTILS}" ${ARCHIVES} DEPENDS ${ARCHIVES} "${ROOT}/port/tools/modules.py")

if(DUKEMP_XBOX_CORE_ONLY)
    add_library(xbox_core_table OBJECT "${CMAKE_BINARY_DIR}/modules_table.cpp" engine/modules.cpp)
    target_include_directories(xbox_core_table PRIVATE platform engine)
    target_compile_definitions(xbox_core_table PRIVATE DUKEMP_XBOX=1)
    target_compile_options(xbox_core_table PRIVATE -std=gnu++17 -fno-addrsig -fno-exceptions -fno-rtti -fno-threadsafe-statics)
    add_custom_target(xbox_core ALL DEPENDS ${ARCHIVES} "${CMAKE_BINARY_DIR}/modules_table.cpp")
    add_library(xbox_core_numeric OBJECT platform/xbox_numeric.c)
    target_include_directories(xbox_core_numeric PRIVATE "${DUKEMP_FFC_DIR}" platform)
    target_compile_options(xbox_core_numeric PRIVATE -std=gnu11 -ffp-contract=off -fno-addrsig -O2)
    add_library(xbox_core_calendar OBJECT platform/xbox_calendar.c)
    target_include_directories(xbox_core_calendar PRIVATE platform)
    target_compile_options(xbox_core_calendar PRIVATE -std=gnu11 -ffp-contract=off -fno-addrsig -O2)
    add_dependencies(xbox_core xbox_core_table xbox_core_numeric xbox_core_calendar)
    return()
endif()

if(TARGET granny-objects)
    set_target_properties(granny-objects PROPERTIES EXCEPTIONS ON)
    # tools/survey.py knows only the modules of config/link.json, so here the build itself stops at a pointer that loses bits
    target_compile_options(granny-objects PRIVATE -Werror=pointer-to-int-cast -Werror=int-to-pointer-cast -Werror=void-pointer-to-int-cast)
endif()

set(PROGRAM engine/modules.cpp platform/sdl_files.cpp platform/store.cpp platform/sdl_system.cpp platform/sdl_window.cpp platform/sdl_sound.cpp platform/sdl_gamepad.cpp platform/sdl_main.cpp platform/pc_crash.cpp platform/android.cpp platform/vita.cpp platform/gl_queue.cpp platform/gl_programs.cpp platform/aside.cpp platform/talk.cpp platform/trace.cpp platform/speed.cpp platform/sort.cpp "${CMAKE_BINARY_DIR}/modules_table.cpp")
if(ANDROID)
    add_library(main SHARED ${PROGRAM})
else()
    add_executable(main ${PROGRAM})
    set_target_properties(main PROPERTIES OUTPUT_NAME dukemp)
endif()
target_include_directories(main PRIVATE platform engine)  # not include/: that is for src/
target_compile_options(main PRIVATE -std=gnu++17 -nostdinc++ -fno-exceptions -fno-rtti -fno-threadsafe-statics -Wall)
if(APPLE)  # nothing but main can be seen from outside: else the libraries of the system would take the operator new of the engine
    list(TRANSFORM ARCHIVES PREPEND "-Wl,-force_load," OUTPUT_VARIABLE WHOLE)
    target_link_options(main PRIVATE ${WHOLE} -Wl,-exported_symbol,_main)
else()
    target_link_options(main PRIVATE -Wl,--whole-archive ${ARCHIVES} -Wl,--no-whole-archive)
endif()
target_link_libraries(main PRIVATE xiph SDL3::SDL3)
if(ANDROID)  # what throw and catch in granny.dll need; the program has no other C++ library
    target_link_libraries(main PRIVATE -lc++abi)
elseif(DUKEMP_SAN)  # only for tests, tests/sanitize/toolchain-linux.cmake
    target_sources(main PRIVATE tests/sanitize/linux.cpp)
    target_link_libraries(main PRIVATE -lsupc++ -lm)
elseif(NINTENDO_SWITCH)  # toolchain-switch.cmake; everything is in the one file that the homebrew menu starts
    add_custom_command(TARGET main POST_BUILD COMMAND "${DEVKITPRO}/tools/bin/nacptool" --create "Duke Nukem: Manhattan Project" "dukemp_recon" "0.2.8" "${CMAKE_BINARY_DIR}/dukemp.nacp"
        COMMAND "${DEVKITPRO}/tools/bin/elf2nro" $<TARGET_FILE:main> "${CMAKE_BINARY_DIR}/dukemp.nro" "--icon=${DEVKITPRO}/libnx/default_icon.jpg" "--nacp=${CMAKE_BINARY_DIR}/dukemp.nacp" VERBATIM)
elseif(VITA)  # toolchain-vita.cmake; the package that VitaShell installs
    target_link_libraries(main PRIVATE -lvitaGL -lvitashark -lSceShaccCgExt -lmathneon -ltaihen_stub -lSceShaccCg_stub -lSceKernelDmacMgr_stub -lSceCommonDialog_stub -lSceGxm_stub -lSceDisplay_stub -lSceAppMgr_stub -lScePower_stub -lm)
    # ATTRIBUTE2=12: the large share of the memory. The program is not marked as safe, because the compiler of the shaders is a module from outside of the package
    add_custom_command(TARGET main POST_BUILD COMMAND "${VITASDK}/bin/vita-elf-create" -s $<TARGET_FILE:main> dukemp.velf
        COMMAND "${VITASDK}/bin/vita-make-fself" -c dukemp.velf eboot.bin
        COMMAND "${VITASDK}/bin/vita-mksfoex" -s APP_VER=00.22 -s TITLE_ID=DKMP00001 -d ATTRIBUTE2=12 "Duke Nukem: Manhattan Project" param.sfo
        COMMAND "${VITASDK}/bin/vita-pack-vpk" -s param.sfo -b eboot.bin -a "${CMAKE_CURRENT_SOURCE_DIR}/icon/vita.png=sce_sys/icon0.png" dukemp.vpk VERBATIM)
elseif(NOT WIN32)  # Linux and macOS, toolchain-linux.cmake and toolchain-mac.cmake; the library of SDL3 is looked for beside the program first
    if(APPLE)
        set_target_properties(main PROPERTIES INSTALL_RPATH "@executable_path")
    else()
        target_link_libraries(main PRIVATE -static-libstdc++ -static-libgcc -lm -pthread)  # -pthread: a library of its own before glibc 2.34 (platform/speed.cpp)
        set_target_properties(main PROPERTIES INSTALL_RPATH "$ORIGIN")
    endif()
    set_target_properties(main PROPERTIES BUILD_WITH_INSTALL_RPATH ON)
    add_custom_command(TARGET main POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3> "$<TARGET_FILE_DIR:main>/$<TARGET_SONAME_FILE_NAME:SDL3::SDL3>"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/icon/dukemp.png" $<TARGET_FILE_DIR:main>)  # for the window
else()
    target_link_libraries(main PRIVATE -static-libgcc -Wl,-Bstatic -lsupc++ -lstdc++ -lwinpthread -Wl,-Bdynamic)
endif()
if(WIN32)
    # SDL gives the window the first icon of the program
    file(WRITE "${CMAKE_BINARY_DIR}/icon.rc" "1 ICON \"${CMAKE_CURRENT_SOURCE_DIR}/icon/dukemp.ico\"\n")
    add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/icon.obj" COMMAND "${DUKEMP_BINUTILS}/windres" -O coff "${CMAKE_BINARY_DIR}/icon.rc" "${CMAKE_BINARY_DIR}/icon.obj" DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/icon/dukemp.ico" VERBATIM)
    target_sources(main PRIVATE "${CMAKE_BINARY_DIR}/icon.obj")
    add_custom_command(TARGET main POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:main>)
endif()

if(DUKEMP_ALIGN)
    target_sources(main PRIVATE tests/sanitize/alignment.cpp)
endif()
if(DUKEMP_SANITIZE AND WIN32)
    set_property(SOURCE "${ROOT}/src/prism3d/memory.cpp" APPEND PROPERTY COMPILE_OPTIONS -fno-sanitize=all -fno-access-control)
    add_library(sanitize-runtime OBJECT tests/sanitize/runtime.c)
    target_compile_options(sanitize-runtime PRIVATE -fno-sanitize=all)
    target_compile_options(xiph PRIVATE -fno-sanitize=undefined,float-cast-overflow)
    target_link_libraries(main PRIVATE $<TARGET_OBJECTS:sanitize-runtime> "${DUKEMP_ASAN}")
    add_custom_command(TARGET main POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${DUKEMP_ASAN}" $<TARGET_FILE_DIR:main>)
endif()

# The mixer alone, for port/tests/run.py sounds
if(WIN32)
    add_executable(sound_files EXCLUDE_FROM_ALL tests/sound_files.cpp platform/trace.cpp platform/speed.cpp)
    target_link_libraries(sound_files PRIVATE xiph SDL3::SDL3)
    set_target_properties(sound_files PROPERTIES WIN32_EXECUTABLE OFF)
endif()

# The module granny alone, for port/tests/run.py granny
if(WIN32 AND TARGET granny-objects)
    add_library(granny_guard OBJECT EXCLUDE_FROM_ALL tests/granny_guard.cpp)  # without the flags of the engine: it includes the windows.h of the system
    target_compile_options(granny_guard PRIVATE -nostdinc++)
    add_library(granny_dump-objects OBJECT EXCLUDE_FROM_ALL tests/granny_dump.cpp)
    target_link_libraries(granny_dump-objects PRIVATE engine-flags)
    set(a "${CMAKE_BINARY_DIR}/modules/granny")
    add_custom_command(OUTPUT "${a}_dump.a"
        COMMAND ${PY} "${ROOT}/port/tools/modules.py" isolate granny_dump "${a}_dump.a" "${DUKEMP_BINUTILS}" "${a}.a" < "${a}_dump.txt"
        DEPENDS $<TARGET_OBJECTS:granny_dump-objects> "${a}.a" "${ROOT}/port/tools/modules.py")
    file(GENERATE OUTPUT "${a}_dump.txt" CONTENT "$<JOIN:$<TARGET_OBJECTS:granny_dump-objects>,\n>\n")
    add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/granny_table.cpp"
        COMMAND ${PY} "${ROOT}/port/tools/modules.py" table "${CMAKE_BINARY_DIR}/granny_table.cpp" "${DUKEMP_BINUTILS}" "${a}.a" DEPENDS "${a}.a" "${ROOT}/port/tools/modules.py")
    add_executable(granny_dump EXCLUDE_FROM_ALL $<TARGET_OBJECTS:granny_guard> engine/modules.cpp platform/pc_crash.cpp "${CMAKE_BINARY_DIR}/granny_table.cpp" "${a}_dump.a")
    set_source_files_properties("${a}_dump.a" PROPERTIES EXTERNAL_OBJECT ON GENERATED ON)
    target_include_directories(granny_dump PRIVATE platform engine)
    target_compile_options(granny_dump PRIVATE -std=gnu++17 -nostdinc++ -fno-exceptions -fno-rtti -fno-threadsafe-statics)
    target_link_options(granny_dump PRIVATE -static-libgcc -Wl,--wrap=malloc,--wrap=free -Wl,--whole-archive "${a}.a" -Wl,--no-whole-archive)
    target_link_libraries(granny_dump PRIVATE -Wl,-Bstatic -lsupc++ -lstdc++ -lwinpthread -Wl,-Bdynamic)
endif()
