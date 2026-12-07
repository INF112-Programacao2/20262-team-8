cmake_minimum_required(VERSION 3.28)
project(reservas LANGUAGES CXX)

# Padrao de linguagem compartilhado por todas as IDEs e compiladores.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Gera compile_commands.json quando o gerador utilizado oferece suporte
# (por exemplo, Ninja e Makefiles). IDEs que usam CMake podem ler o projeto
# diretamente, sem depender desse arquivo.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BUILD_GUI "Compilar a interface grafica SFML" ON)
option(BUILD_HEADLESS "Compilar o executavel de simulacao em lote" OFF)
option(RESERVAS_FETCH_SFML "Baixar SFML 3 se nao houver instalacao compativel" ON)

if(NOT BUILD_GUI AND NOT BUILD_HEADLESS)
    message(FATAL_ERROR "Ative BUILD_GUI, BUILD_HEADLESS ou ambos.")
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Tipo de compilacao" FORCE)
endif()

# O nucleo de dominio e compartilhado pela GUI e pelo Headless.
file(GLOB_RECURSE FONTES_DOMINIO CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/modelos/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/politicas/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/estrategias/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/sistema/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/util/*.cpp")

function(configurar_alvo_cpp alvo)
    target_include_directories(${alvo} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_features(${alvo} PRIVATE cxx_std_17)

    if(MSVC)
        target_compile_options(${alvo} PRIVATE /W4 /permissive-)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
        target_compile_options(${alvo} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

if(BUILD_GUI)
    # Primeiro tenta usar uma instalacao SFML 3 disponibilizada pelo sistema.
    # Tambem aceita uma instalacao local em ./SFML, sem caminho absoluto fixo.
    list(APPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/SFML")
    find_package(SFML 3 CONFIG QUIET COMPONENTS Graphics)

    # Se nao houver SFML 3 instalado, pode baixa-lo automaticamente.
    if(NOT SFML_FOUND)
        if(NOT RESERVAS_FETCH_SFML)
            message(FATAL_ERROR
                "SFML 3 nao encontrado. Instale SFML 3 ou configure com "
                "-DRESERVAS_FETCH_SFML=ON para permitir o download automatico.")
        endif()

        message(STATUS "SFML 3 nao encontrado: obtendo SFML 3.0.0 pela internet...")
        include(FetchContent)
        set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
        set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
        set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
        set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        set(SFML_BUILD_TEST_SUITE OFF CACHE BOOL "" FORCE)

        FetchContent_Declare(SFML
            GIT_REPOSITORY https://github.com/SFML/SFML.git
            GIT_TAG 3.0.0
            GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(SFML)
    endif()

    add_executable(reservas ${FONTES_DOMINIO} src/main.cpp src/gui/app.cpp src/gui/app_acoes.cpp src/gui/app_telas.cpp)
    configurar_alvo_cpp(reservas)
    target_link_libraries(reservas PRIVATE SFML::Graphics)

    # Mantem o executavel na raiz do projeto para compatibilidade com Makefile.
    set_target_properties(reservas PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_SOURCE_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_CURRENT_SOURCE_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

if(BUILD_HEADLESS)
    # A compilacao Headless nao procura, baixa nem vincula SFML.
    add_executable(reservas-lote ${FONTES_DOMINIO} src/main_lote.cpp)
    configurar_alvo_cpp(reservas-lote)
endif()
