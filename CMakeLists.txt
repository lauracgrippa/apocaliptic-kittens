# FONTE: Adaptado do repositorio base de INF01047 (https://github.com/cgvis-inf-ufrgs/cgvis-base-trabalho-final),
# originalmente baseado no projeto castor do PET INF/UFRGS (https://github.com/petcomputacaoufrgs/castor-fcg),
# com algumas modificações vindas do arquivo CMakeLists.txt criado
# pelos alunos Luis Melo e Santiago Gonzaga em 2023/1.

# Arquivos fonte C/C++. Inclua nesta lista todos os arquivos que devem
# ser compilados.
set(SOURCES
  src/main.cpp
  src/correcao.cpp
  src/textrendering.cpp
  src/tiny_obj_loader.cpp
  src/stb_image.cpp
  src/glad.c
)

# Jogo "Apocaliptic Kittens" (originalmente em legacy/*.zip). É o alvo
# padrão: "cmake --build build" compila só o jogo e o alvo "run" o executa.
# O main do código base do laboratório continua disponível com
# "cmake --build build --target main".
set(PREVIEW_SOURCES
  src/preview.cpp
  src/collisions.cpp
  src/overlay.cpp
  src/tiny_obj_loader.cpp
  src/stb_image.cpp
  src/glad.c
)

cmake_minimum_required(VERSION 3.10)

project(LAB_FCG VERSION 1.0.0)

set(CMAKE_CXX_STANDARD          11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS        OFF)

if(WIN32)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG   "${PROJECT_SOURCE_DIR}/bin/Debug")
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE "${PROJECT_SOURCE_DIR}/bin/Release")
elseif(APPLE)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/bin/macOS")
elseif(UNIX)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/bin/Linux")
endif()

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()
message(STATUS
  "Build type: ${CMAKE_BUILD_TYPE}

               Change the build type on the command line with

                   -DCMAKE_BUILD_TYPE=type

               for type in {Release, Debug, RelWithDebInfo}.
")

set(EXECUTABLE_NAME main)

# Verifica se todos os arquivos fonte estão presentes no diretório
# atual. Se não estão, avisa sobre CMakeLists mal configurado.
foreach(source_file IN LISTS SOURCES PREVIEW_SOURCES)
  if(NOT EXISTS ${PROJECT_SOURCE_DIR}/${source_file})
    message(FATAL_ERROR "
O arquivo ${PROJECT_SOURCE_DIR}/${source_file} não existe.
Por favor, atualize a lista de arquivos fonte no arquivo CMakeLists.txt.")
    break()
  endif()
endforeach()

add_executable(${EXECUTABLE_NAME} EXCLUDE_FROM_ALL ${SOURCES})

target_include_directories(${EXECUTABLE_NAME} BEFORE PRIVATE ${PROJECT_SOURCE_DIR}/include)

set(PREVIEW_EXECUTABLE_NAME apocaliptic_preview)
add_executable(${PREVIEW_EXECUTABLE_NAME} ${PREVIEW_SOURCES})
target_include_directories(${PREVIEW_EXECUTABLE_NAME} BEFORE PRIVATE ${PROJECT_SOURCE_DIR}/include)
set_target_properties(${PREVIEW_EXECUTABLE_NAME} PROPERTIES CXX_STANDARD 17)
set_property(DIRECTORY ${PROJECT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${PREVIEW_EXECUTABLE_NAME})

# data/ do main do laboratório são relativos: ../../data). "run" e "run_preview" executam o jogo;
# data/ são relativos: ../../data). "run" e "run_preview" executam o jogo;
# "run_main" executa o main do laboratório.
add_custom_target(run
    COMMAND ${CMAKE_COMMAND} -E chdir $<TARGET_FILE_DIR:${PREVIEW_EXECUTABLE_NAME}> $<TARGET_FILE:${PREVIEW_EXECUTABLE_NAME}>
    DEPENDS ${PREVIEW_EXECUTABLE_NAME}
    USES_TERMINAL
)
add_custom_target(run_preview DEPENDS run)

# "pacote": pasta portatil com o jogo (executavel + data/ + shaders) e um .zip dela, em bin/.
# O executavel acha data/ e src/ ao lado dele (ver entrarNaRaizDoJogo em src/preview.cpp).
set(PACOTE_DIR ${PROJECT_SOURCE_DIR}/bin/pacote/ApocalipticKittens)
set(PACOTE_ZIP ${PROJECT_SOURCE_DIR}/bin/pacote/ApocalipticKittens-${CMAKE_SYSTEM_NAME}.zip)
add_custom_target(pacote
    COMMAND ${CMAKE_COMMAND} -E remove_directory ${PACOTE_DIR}
    COMMAND ${CMAKE_COMMAND} -E remove -f ${PACOTE_ZIP}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${PACOTE_DIR}/src
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:${PREVIEW_EXECUTABLE_NAME}> ${PACOTE_DIR}/
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${PROJECT_SOURCE_DIR}/data ${PACOTE_DIR}/data
    COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_SOURCE_DIR}/src/preview_vertex.glsl ${PROJECT_SOURCE_DIR}/src/preview_fragment.glsl ${PACOTE_DIR}/src/
    COMMAND ${CMAKE_COMMAND} -E chdir ${PROJECT_SOURCE_DIR}/bin/pacote ${CMAKE_COMMAND} -E tar cf ${PACOTE_ZIP} --format=zip ApocalipticKittens
    COMMAND ${CMAKE_COMMAND} -E echo "Pacote: ${PACOTE_DIR} e ${PACOTE_ZIP}"
    DEPENDS ${PREVIEW_EXECUTABLE_NAME}
    VERBATIM
)
add_custom_target(run_main
    COMMAND ${CMAKE_COMMAND} -E chdir $<TARGET_FILE_DIR:${EXECUTABLE_NAME}> $<TARGET_FILE:${EXECUTABLE_NAME}>
    DEPENDS ${EXECUTABLE_NAME}
    USES_TERMINAL
)

if(WIN32)

  if(MINGW)

    # Aqui tentamos descobrir qual libc do Widows está sendo usada
    # pelo compilador MinGW: msvcrt (antiga) ou ucrt (nova). Também
    # diferenciamos entre um compilador 32-bits (antigo) ou 64-bits.
    # Para isso, buscamos pela ocorrência de algumas strings
    # específicas no output do comando "-v" do GCC, que lista os
    # parâmetros de configuração do compilador.
    # TODO: Testar com compilador llvm/clang.
    execute_process(
      COMMAND ${CMAKE_CXX_COMPILER} "-v"
      ERROR_VARIABLE  COMPILER_VERSION_OUTPUT
      RESULT_VARIABLE COMPILER_VERSION_RESULT
    )

    if (COMPILER_VERSION_RESULT EQUAL 0)
      # NOTE: É importante que o primeiro teste seja buscando pela
      # string ucrt64 no output do compilador, pois a string "mingw64"
      # sempre aparece no output (mesmo quando ucrt64 é a libc utilizada).
      if (COMPILER_VERSION_OUTPUT MATCHES "ucrt64")
        set(LIBGLFW ${PROJECT_SOURCE_DIR}/lib-ucrt-64/libglfw3.a)
      elseif (COMPILER_VERSION_OUTPUT MATCHES "mingw64")
        set(LIBGLFW ${PROJECT_SOURCE_DIR}/lib-mingw-64/libglfw3.a)
      else()
        set(LIBGLFW ${PROJECT_SOURCE_DIR}/lib-mingw-32/libglfw3.a)
      endif()
    else()
      message(FATAL_ERROR "Failed to get MinGW compiler version.")
    endif()

  elseif(MSVC)
    set(LIBGLFW ${PROJECT_SOURCE_DIR}/lib-vc2022/glfw3.lib)
  else()
    message(FATAL_ERROR "This CMakeLists.txt file only supports MINGW or MSVC toolchain on Windows.")
  endif()

  message(STATUS "LIBGLFW = ${LIBGLFW}")

  target_link_libraries(${EXECUTABLE_NAME} ${LIBGLFW} gdi32 opengl32)
  target_link_libraries(${PREVIEW_EXECUTABLE_NAME} ${LIBGLFW} gdi32 opengl32 user32 shell32)

  if(MINGW)
    # Linka o runtime do MinGW (libgcc, libstdc++, winpthread) estaticamente,
    # para que os executáveis rodem fora do terminal do MSYS2 sem precisar
    # de libgcc_s_seh-1.dll / libstdc++-6.dll no PATH.
    target_link_libraries(${EXECUTABLE_NAME} -static)
    target_link_libraries(${PREVIEW_EXECUTABLE_NAME} -static)
  endif()

elseif(APPLE)

  # macOS: GLFW instalado pelo Homebrew (brew install glfw).
  target_compile_options(${EXECUTABLE_NAME} PRIVATE -Wall -Wno-unused-function -Wno-deprecated-declarations)
  target_compile_options(${PREVIEW_EXECUTABLE_NAME} PRIVATE -Wall -Wno-unused-function -Wno-deprecated-declarations)
  find_library(GLFW_LIBRARY NAMES glfw glfw3 HINTS /opt/homebrew/lib /usr/local/lib)
  if(NOT GLFW_LIBRARY)
    message(FATAL_ERROR "GLFW não encontrado. Instale com: brew install glfw")
  endif()
  find_library(OPENGL_FRAMEWORK OpenGL)
  find_library(COCOA_FRAMEWORK Cocoa)
  find_library(IOKIT_FRAMEWORK IOKit)
  find_library(COREVIDEO_FRAMEWORK CoreVideo)
  foreach(target_name IN ITEMS ${EXECUTABLE_NAME} ${PREVIEW_EXECUTABLE_NAME})
    target_link_libraries(${target_name} ${GLFW_LIBRARY} ${OPENGL_FRAMEWORK} ${COCOA_FRAMEWORK} ${IOKIT_FRAMEWORK} ${COREVIDEO_FRAMEWORK})
  endforeach()

elseif(UNIX)

  target_compile_options(${EXECUTABLE_NAME} PRIVATE -Wall -Wno-unused-function)
  target_compile_options(${PREVIEW_EXECUTABLE_NAME} PRIVATE -Wall -Wno-unused-function)

  find_package(OpenGL REQUIRED)
  find_package(X11 REQUIRED)
  find_library(MATH_LIBRARY m)
  set(THREADS_PREFER_PTHREAD_FLAG ON)
  find_package(Threads REQUIRED)
  target_link_libraries(${EXECUTABLE_NAME}
    ${CMAKE_DL_LIBS}
    ${MATH_LIBRARY}
    ${PROJECT_SOURCE_DIR}/lib-linux/libglfw3.a
    ${CMAKE_THREAD_LIBS_INIT}
    ${OPENGL_LIBRARIES}
    ${X11_LIBRARIES}
    ${X11_Xrandr_LIB}
    ${X11_Xcursor_LIB}
    ${X11_Xinerama_LIB}
  )
  target_link_libraries(${PREVIEW_EXECUTABLE_NAME}
    ${CMAKE_DL_LIBS}
    ${MATH_LIBRARY}
    ${PROJECT_SOURCE_DIR}/lib-linux/libglfw3.a
    ${CMAKE_THREAD_LIBS_INIT}
    ${OPENGL_LIBRARIES}
    ${X11_LIBRARIES}
    ${X11_Xrandr_LIB}
    ${X11_Xcursor_LIB}
    ${X11_Xinerama_LIB}
  )

endif()
