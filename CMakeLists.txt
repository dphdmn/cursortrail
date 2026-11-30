cmake_minimum_required(VERSION 3.16)
project(CursorTrail)

set(CMAKE_CXX_STANDARD 17)

include_directories(CursorTrail)
include_directories(CursorTrail/include)
include_directories(CursorTrail/lib)
include_directories(CursorTrail/include/glad)
include_directories(CursorTrail/include/GLFW)
include_directories(CursorTrail/include/KHR)
include_directories(CursorTrail/include/stb)

# Only these sources participate in the Windows renderer. The old software DIB
# renderer sources were removed from the build.
set(CURSOR_SOURCES
        CursorTrail/lib/glad.c
        CursorTrail/lib/stb.cpp
        CursorTrail/CursorTrail.cpp
        CursorTrail/OsuOverlay.cpp
        CursorTrail/Config.cpp
        CursorTrail/Presets.cpp
        CursorTrail/Sprite.cpp)

if(WIN32)
    add_executable(CursorTrail.Engine WIN32 ${CURSOR_SOURCES})
    add_executable(CursorTrail.Guard WIN32 CursorTrail/Guard.cpp)
    target_link_libraries(CursorTrail.Guard advapi32 shell32 user32)
    set(OpenGlLibs opengl32 user32 gdi32 ole32 comctl32 shell32 advapi32
            ${CMAKE_CURRENT_SOURCE_DIR}/CursorTrail/lib/glfw3.lib)
else()
    add_executable(CursorTrail.Engine ${CURSOR_SOURCES})
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GLFW3 REQUIRED glfw3)
    find_package(OpenGL REQUIRED)
    set(OpenGlLibs ${OPENGL_LIBRARIES} ${GLFW3_LIBRARIES})
    include_directories(${GLFW3_INCLUDE_DIRS})
endif()

target_link_libraries(CursorTrail.Engine ${OpenGlLibs})

if(WIN32)
    if(CMAKE_VS_MSBUILD_COMMAND)
        set(WPF_MSBUILD "${CMAKE_VS_MSBUILD_COMMAND}")
    else()
        set(WPF_MSBUILD
            "C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/MSBuild/Current/Bin/amd64/MSBuild.exe")
    endif()

    set(WPF_UI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/CursorTrail.UI")
    set(WPF_PROJECT "CursorTrail.UI.csproj")
    set(WPF_EXE "CursorTrail.exe")
    set(DIST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/dist")

    # The engine and guard are embedded resources; the final artifact is only
    # CursorTrail.exe. Building in an out-of-tree directory keeps the repo clean.
    add_custom_command(TARGET CursorTrail.Engine POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E env --unset=LIB
                    "CURSORTRAIL_RUNTIME_DIR=$<TARGET_FILE_DIR:CursorTrail.Engine>"
                    "${WPF_MSBUILD}" "${WPF_PROJECT}"
                    /nologo /t:Rebuild /p:Configuration=Release /p:Platform=AnyCPU /v:minimal
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${DIST_DIR}"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "${WPF_UI_DIR}/bin/Release/${WPF_EXE}"
                    "${DIST_DIR}/${WPF_EXE}"
            WORKING_DIRECTORY "${WPF_UI_DIR}"
            COMMENT "Building single-file tray app: dist/CursorTrail.exe"
            VERBATIM)
endif()
