cmake_minimum_required(VERSION 3.18)

macro(default var value)
    if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
        set(${var} "${value}")
    endif()
endmacro()

cmake_host_system_information(RESULT cores QUERY NUMBER_OF_LOGICAL_CORES)
default(CC gcc)
default(CXX g++)
default(AR ar)
default(GENERATOR "MinGW Makefiles")
default(JOBS ${cores})
default(BUILD_DIR build)
default(INC_DIR include)
default(THIRD_DIR third_party)
default(EXTRA_CMAKE_FLAGS "")

get_filename_component(ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
foreach(v BUILD_DIR INC_DIR THIRD_DIR)
    get_filename_component(${v} "${${v}}" ABSOLUTE BASE_DIR "${ROOT}")
endforeach()
separate_arguments(EXTRA_FLAGS UNIX_COMMAND "${EXTRA_CMAKE_FLAGS}")

set(DEPS_OUT "${BUILD_DIR}/deps")
set(DOWNLOADS "${THIRD_DIR}/downloads")

set(GLFW_VERSION 3.4)
set(GLFW_URL https://github.com/glfw/glfw/releases/download/${GLFW_VERSION}/glfw-${GLFW_VERSION}.zip)
set(GLFW_SHA256 b5ec004b2712fd08e8861dc271428f048775200a2df719ccf575143ba749a3e9)

set(GLEW_VERSION 2.2.0)
set(GLEW_URL https://github.com/nigels-com/glew/releases/download/glew-${GLEW_VERSION}/glew-${GLEW_VERSION}.tgz)
set(GLEW_SHA256 d4fc82893cfb00109578d0a1a2337fb8ca335b3ceccf97b97e5cc7f08e4353e1)

set(GLM_VERSION 1.0.1)
set(GLM_URL https://github.com/g-truc/glm/releases/download/${GLM_VERSION}/glm-${GLM_VERSION}-light.zip)
set(GLM_SHA256 9a995de4da09723bd33ef194e6b79818950e5a8f2e154792f02e4615277cfb8d)

set(OPENAL_VERSION 1.24.3)
set(OPENAL_URL https://github.com/kcat/openal-soft/releases/download/${OPENAL_VERSION}/openal-soft-${OPENAL_VERSION}.tar.bz2)
set(OPENAL_SHA256 cb5e6197a1c0da0edcf2a81024953cc8fa8545c3b9474e48c852af709d587892)

set(STB_COMMIT 21866938dc8288aec83f31bb02e655a0d3847cd7)
set(STB_URL https://raw.githubusercontent.com/nothings/stb/${STB_COMMIT}/stb_image.h)
set(STB_SHA256 dfc2aadda6295f67f677587773f25e5bf8c8ad427ed0db7c518525c91e72e020)

set(MINIMP3_COMMIT 601b520ca4cb72937a11bfb8e257d27d0205d895)
set(MINIMP3_URL https://raw.githubusercontent.com/lieff/minimp3/${MINIMP3_COMMIT})
set(MINIMP3_SHA256 329779f0a72c8b2169e020ddbf358567543b20c96b0d7e5a84862dc86708d203)
set(MINIMP3_EX_SHA256 69ea568a51df8f488e17f5226953ef699ea698cae4cb63ea870de5a922e4dc2f)

set(GLFW_DIR "${THIRD_DIR}/glfw-${GLFW_VERSION}")
set(GLEW_DIR "${THIRD_DIR}/glew-${GLEW_VERSION}")
set(GLM_DIR "${THIRD_DIR}/glm-${GLM_VERSION}")
set(OPENAL_DIR "${THIRD_DIR}/openal-soft-${OPENAL_VERSION}")

function(say)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E echo "${ARGN}")
endfunction()

function(run)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "Command failed (exit code ${rc}):\n  ${ARGN}")
    endif()
endfunction()

function(fetch label url file sha256)
    string(TOLOWER "${sha256}" want)
    get_filename_component(dir "${file}" DIRECTORY)
    file(MAKE_DIRECTORY "${dir}")

    if(EXISTS "${file}")
        file(SHA256 "${file}" have)
        if(have STREQUAL want)
            return()
        endif()
        file(REMOVE "${file}")
    endif()

    say("Downloading ${label}")
    find_program(CURL_EXE NAMES curl.exe curl)

    foreach(attempt RANGE 1 3)
        set(rc 1)
        set(reason "")
        if(CURL_EXE)
            execute_process(COMMAND "${CURL_EXE}" -L --fail --silent --show-error --ssl-no-revoke
                -o "${file}" "${url}" RESULT_VARIABLE rc ERROR_VARIABLE reason)
        else()
            file(DOWNLOAD "${url}" "${file}" STATUS status TLS_VERIFY ON)
            list(GET status 0 rc)
            list(GET status 1 reason)
        endif()

        if(rc EQUAL 0 AND EXISTS "${file}")
            file(SHA256 "${file}" got)
            if(got STREQUAL want)
                return()
            endif()
            message(STATUS "attempt ${attempt}: the download has the wrong hash, discarding it")
        else()
            message(STATUS "attempt ${attempt} failed: ${reason}")
        endif()
        file(REMOVE "${file}")
    endforeach()

    message(FATAL_ERROR "\nCould not download a valid copy of\n  ${url}\n"
            "Check your internet connection and run make again. If the download works but the "
            "hash is rejected, the file at that URL has changed and the pinned hash in "
            "scripts/deps.cmake needs updating.")
endfunction()

function(unpack archive into marker)
    if(EXISTS "${marker}")
        return()
    endif()
    file(MAKE_DIRECTORY "${into}")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E tar xf "${archive}"
        WORKING_DIRECTORY "${into}" RESULT_VARIABLE rc)
    if(NOT rc EQUAL 0 OR NOT EXISTS "${marker}")
        message(FATAL_ERROR "Could not unpack ${archive} into ${into}")
    endif()
endfunction()

function(install_headers from to marker)
    if(NOT EXISTS "${marker}")
        file(MAKE_DIRECTORY "${to}")
        run("${CMAKE_COMMAND}" -E copy_directory "${from}" "${to}")
    endif()
endfunction()

function(force_define file name)
    file(READ "${file}" text)
    string(FIND "${text}" "GLIM: ${name}" found)
    if(found EQUAL -1)
        file(WRITE "${file}"
            "/* GLIM: ${name} is forced on, because GLIM ships this library inside its own\n"
            "   libraries. Without it the header would expect a separate DLL. */\n"
            "#ifndef ${name}\n#define ${name}\n#endif\n\n${text}")
    endif()
endfunction()

function(cmake_project label src bin)
    if(NOT EXISTS "${bin}/CMakeCache.txt")
        say("Building ${label}")
        execute_process(COMMAND "${CMAKE_COMMAND}" -S "${src}" -B "${bin}" -G "${GENERATOR}" -Wno-dev
            --log-level=WARNING --no-warn-unused-cli
            -DCMAKE_BUILD_TYPE=Release -DCMAKE_RULE_MESSAGES=OFF -DCMAKE_TARGET_MESSAGES=OFF
            -DCMAKE_C_FLAGS=-w -DCMAKE_CXX_FLAGS=-w
            -DCMAKE_C_COMPILER=${CC} -DCMAKE_CXX_COMPILER=${CXX}
            -DCMAKE_SH=CMAKE_SH-NOTFOUND
            ${ARGN} ${EXTRA_FLAGS}
            RESULT_VARIABLE rc)
        if(NOT rc EQUAL 0)
            file(REMOVE_RECURSE "${bin}")
            message(FATAL_ERROR "Configuring ${label} failed (see the messages above).")
        endif()
    endif()
    set(native "")
    if(GENERATOR MATCHES "Makefiles")
        set(native -- --no-print-directory)
    endif()
    run("${CMAKE_COMMAND}" --build "${bin}" --parallel ${JOBS} ${native})
endfunction()

fetch("GLFW ${GLFW_VERSION}" ${GLFW_URL} "${DOWNLOADS}/glfw-${GLFW_VERSION}.zip" ${GLFW_SHA256})
unpack("${DOWNLOADS}/glfw-${GLFW_VERSION}.zip" "${THIRD_DIR}" "${GLFW_DIR}/include/GLFW/glfw3.h")

fetch("GLEW ${GLEW_VERSION}" ${GLEW_URL} "${DOWNLOADS}/glew-${GLEW_VERSION}.tgz" ${GLEW_SHA256})
unpack("${DOWNLOADS}/glew-${GLEW_VERSION}.tgz" "${THIRD_DIR}" "${GLEW_DIR}/include/GL/glew.h")

fetch("GLM ${GLM_VERSION}" ${GLM_URL} "${DOWNLOADS}/glm-${GLM_VERSION}.zip" ${GLM_SHA256})
unpack("${DOWNLOADS}/glm-${GLM_VERSION}.zip" "${GLM_DIR}" "${GLM_DIR}/glm/glm.hpp")

fetch("OpenAL Soft ${OPENAL_VERSION}" ${OPENAL_URL} "${DOWNLOADS}/openal-soft-${OPENAL_VERSION}.tar.bz2" ${OPENAL_SHA256})
unpack("${DOWNLOADS}/openal-soft-${OPENAL_VERSION}.tar.bz2" "${THIRD_DIR}" "${OPENAL_DIR}/CMakeLists.txt")

fetch("stb_image" ${STB_URL} "${INC_DIR}/STB/stb_image.h" ${STB_SHA256})
fetch("minimp3" ${MINIMP3_URL}/minimp3.h "${INC_DIR}/MMP3/minimp3.h" ${MINIMP3_SHA256})
fetch("minimp3_ex" ${MINIMP3_URL}/minimp3_ex.h "${INC_DIR}/MMP3/minimp3_ex.h" ${MINIMP3_EX_SHA256})

install_headers("${GLFW_DIR}/include/GLFW" "${INC_DIR}/GLFW" "${INC_DIR}/GLFW/glfw3.h")
install_headers("${GLM_DIR}/glm" "${INC_DIR}/glm" "${INC_DIR}/glm/glm.hpp")

install_headers("${GLEW_DIR}/include/GL" "${INC_DIR}/GL" "${INC_DIR}/GL/glew.h")
force_define("${INC_DIR}/GL/glew.h" GLEW_STATIC)

install_headers("${OPENAL_DIR}/include/AL" "${INC_DIR}/AL" "${INC_DIR}/AL/al.h")
force_define("${INC_DIR}/AL/al.h" AL_LIBTYPE_STATIC)
force_define("${INC_DIR}/AL/alc.h" AL_LIBTYPE_STATIC)

file(MAKE_DIRECTORY "${DEPS_OUT}")

cmake_project("GLFW ${GLFW_VERSION}" "${GLFW_DIR}" "${DEPS_OUT}/glfw"
    -DGLFW_LIBRARY_TYPE=STATIC -DBUILD_SHARED_LIBS=OFF
    -DGLFW_BUILD_EXAMPLES=OFF -DGLFW_BUILD_TESTS=OFF -DGLFW_BUILD_DOCS=OFF -DGLFW_INSTALL=OFF)
file(GLOB_RECURSE glfw_lib "${DEPS_OUT}/glfw/*libglfw3.a")
list(GET glfw_lib 0 glfw_lib)
if(NOT EXISTS "${glfw_lib}")
    message(FATAL_ERROR "GLFW was built but libglfw3.a was not found under ${DEPS_OUT}/glfw")
endif()

set(glew_obj "${DEPS_OUT}/glew.o")
if(NOT EXISTS "${glew_obj}")
    say("Building GLEW ${GLEW_VERSION}")
    run("${CC}" -O2 -DGLEW_STATIC -DGLEW_NO_GLU "-I${GLEW_DIR}/include"
        -c "${GLEW_DIR}/src/glew.c" -o "${glew_obj}")
endif()

set(graphics_deps "${DEPS_OUT}/graphics-deps.a")
if(NOT EXISTS "${graphics_deps}" OR "${glfw_lib}" IS_NEWER_THAN "${graphics_deps}"
    OR "${glew_obj}" IS_NEWER_THAN "${graphics_deps}")
    run("${CMAKE_COMMAND}" -E copy "${glfw_lib}" "${graphics_deps}")
    run("${AR}" rcs "${graphics_deps}" "${glew_obj}")
endif()

cmake_project("OpenAL Soft ${OPENAL_VERSION}" "${OPENAL_DIR}" "${DEPS_OUT}/openal"
    -DLIBTYPE=STATIC -DALSOFT_INSTALL=OFF -DALSOFT_UTILS=OFF -DALSOFT_EXAMPLES=OFF
    -DALSOFT_TESTS=OFF -DALSOFT_NO_CONFIG_UTIL=ON -DALSOFT_UPDATE_BUILD_VERSION=OFF
    -DALSOFT_BACKEND_PORTAUDIO=OFF -DALSOFT_BACKEND_SDL2=OFF -DALSOFT_BACKEND_JACK=OFF
    -DALSOFT_BACKEND_PIPEWIRE=OFF -DALSOFT_BACKEND_PULSEAUDIO=OFF)

set(openal_lib "${DEPS_OUT}/openal/libOpenAL32.a")
if(NOT EXISTS "${openal_lib}")
    message(FATAL_ERROR "OpenAL Soft was built but ${openal_lib} was not found")
endif()

set(audio_deps "${DEPS_OUT}/audio-deps.a")
if(NOT EXISTS "${audio_deps}" OR "${openal_lib}" IS_NEWER_THAN "${audio_deps}")
    run("${CMAKE_COMMAND}" -E copy "${openal_lib}" "${audio_deps}")
endif()

file(WRITE "${DEPS_OUT}/.stamp" "")
