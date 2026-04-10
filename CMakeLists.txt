cmake_minimum_required(VERSION 3.20)
project(ABP_Game VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MINGW)
    set(ABP_DISABLE_FMOD_DEFAULT OFF)
else()
    set(ABP_DISABLE_FMOD_DEFAULT OFF)
endif()
option(ABP_DISABLE_FMOD "Disable FMOD backend (use silent audio stub)" ${ABP_DISABLE_FMOD_DEFAULT})

# === Configuración de compilación ===
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic -Wconversion -Wshadow")

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -DNDEBUG")
else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g")
endif()

# === Detectar plataforma ===
if(WIN32)
    add_definitions(-DPLATFORM_WINDOWS)
    set(PLATFORM_LIBS ws2_32) # Winsock para networking
elseif(UNIX AND NOT APPLE)
    add_definitions(-DPLATFORM_LINUX)
    set(PLATFORM_LIBS pthread dl rt X11)
elseif(APPLE)
    add_definitions(-DPLATFORM_MACOS)
    set(PLATFORM_LIBS pthread)
endif()

# === Buscar dependencias ===
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 REQUIRED)
find_package(Freetype REQUIRED)
find_package(assimp REQUIRED)

# === FMOD ===
set(FMOD_PATH "${CMAKE_SOURCE_DIR}/Fmod/fmod")

if(NOT ABP_DISABLE_FMOD)
    if(WIN32)
        set(FMOD_LIB_DIR "${FMOD_PATH}/lib/x64")
        if(MINGW)
            set(FMOD_LIBS
                "${FMOD_LIB_DIR}/libfmodL.dll.a"
                "${FMOD_LIB_DIR}/libfmodstudioL.dll.a"
            )
        else()
            set(FMOD_LIBS
                "${FMOD_LIB_DIR}/fmodL_vc.lib"
                "${FMOD_LIB_DIR}/fmodstudioL_vc.lib"
            )
        endif()
    else()
        set(FMOD_LIB_DIR "${FMOD_PATH}/lib")
        set(FMOD_LIBS fmodL fmodstudioL)
    endif()
endif()

include_directories(
    ${FREETYPE_INCLUDE_DIRS}
    ${OPENGL_INCLUDE_DIRS}
    ${GLEW_INCLUDE_DIRS}
    ${ASSIMP_INCLUDE_DIRS}
)

if(NOT ABP_DISABLE_FMOD)
    include_directories(${FMOD_PATH}/include)
endif()

# === Recolectar archivos fuente ===
file(GLOB_RECURSE SOURCES "src/*.cpp")

if(ABP_DISABLE_FMOD)
    list(REMOVE_ITEM SOURCES
        "${CMAKE_SOURCE_DIR}/src/audio/FmodSound.cpp"
        "${CMAKE_SOURCE_DIR}/src/audio/FmodSoundEngine.cpp"
    )
    list(APPEND SOURCES "${CMAKE_SOURCE_DIR}/src/audio/FmodSoundEngineStub.cpp")
endif()

# === Incluir directorios de src ===
file(GLOB_RECURSE INCLUDE_DIRS LIST_DIRECTORIES true "src/*")
list(FILTER INCLUDE_DIRS INCLUDE REGEX ".*src.*")
foreach(DIR ${INCLUDE_DIRS})
    if(IS_DIRECTORY ${DIR})
        include_directories(${DIR})
    endif()
endforeach()

# === Crear ejecutable ===
add_executable(game ${SOURCES})

if(ABP_DISABLE_FMOD)
    target_compile_definitions(game PRIVATE ABP_DISABLE_FMOD=1)
endif()

# === Enlazar bibliotecas ===
target_link_libraries(game
    OpenGL::GL
    GLEW::GLEW
    glfw
    ${FREETYPE_LIBRARIES}
    assimp::assimp
    raylib
    ${PLATFORM_LIBS}
)

if(NOT ABP_DISABLE_FMOD)
    target_link_libraries(game ${FMOD_LIBS})
endif()

# === Configurar RPATH para Linux ===
if(UNIX AND NOT APPLE)
    set_target_properties(game PROPERTIES
        BUILD_RPATH "${FMOD_LIB_DIR}"
        INSTALL_RPATH "$ORIGIN/libs"
    )
endif()

# === Copiar DLLs de FMOD en Windows ===
if(WIN32 AND NOT ABP_DISABLE_FMOD)
    add_custom_command(TARGET game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${FMOD_LIB_DIR}/fmodL.dll"
        "${FMOD_LIB_DIR}/fmodstudioL.dll"
        $<TARGET_FILE_DIR:game>
    )
endif()

# === Copiar Assets ===
add_custom_command(TARGET game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/Assets $<TARGET_FILE_DIR:game>/Assets
)

add_custom_command(TARGET game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/modelos $<TARGET_FILE_DIR:game>/modelos
)

if(NOT ABP_DISABLE_FMOD)
    add_custom_command(TARGET game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/Fmod $<TARGET_FILE_DIR:game>/Fmod
    )
endif()
