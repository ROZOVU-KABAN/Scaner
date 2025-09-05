cmake_minimum_required(VERSION 3.15)
project(scaner VERSION 1.0.0 LANGUAGES CXX)

set(PROJECT_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR})

# Установка стандарта C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Поиск исходных файлов
file(GLOB_RECURSE SOURCES "srv/*.cpp" "srv/*.cxx" "srv/*.cc" "srv/*.c")

# Проверка наличия исходных файлов
if(NOT SOURCES)
    message(FATAL_ERROR "No source files found in srv directory!")
endif()

# Создание исполняемого файла
add_executable(scaner ${SOURCES})

# Добавление директории с заголовочными файлами
target_include_directories(scaner PUBLIC include)

# Настройки компилятора
if(MSVC)
    target_compile_options(scaner PRIVATE /W4 /WX)
else()
    target_compile_options(scaner PRIVATE -Wall -Wextra -pedantic)
endif()