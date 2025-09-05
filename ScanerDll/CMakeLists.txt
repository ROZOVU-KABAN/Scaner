cmake_minimum_required(VERSION 3.12)
project(ScanerDLL VERSION 1.0.0 LANGUAGES CXX)

# Устанавливаем стандарт C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Настройка выходного каталога
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Настройка для Windows DLL
if(WIN32)
    add_definitions(-D_ScanerDLL_EXPORTS)
endif()

# Прямое указание путей к OpenSSL - используем CMAKE_CURRENT_SOURCE_DIR
set(OPENSSL_ROOT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/OpenSSL-Win64)
set(OPENSSL_INCLUDE_DIR ${OPENSSL_ROOT_DIR}/include)
set(OPENSSL_LIB_DIR ${OPENSSL_ROOT_DIR}/lib/VC/x64/MD)

# Проверяем существование папок
if(NOT EXISTS ${OPENSSL_ROOT_DIR})
    message(FATAL_ERROR "OpenSSL directory not found: ${OPENSSL_ROOT_DIR}")
endif()

if(NOT EXISTS ${OPENSSL_INCLUDE_DIR})
    message(FATAL_ERROR "OpenSSL include directory not found: ${OPENSSL_INCLUDE_DIR}")
endif()

if(NOT EXISTS ${OPENSSL_LIB_DIR})
    message(FATAL_ERROR "OpenSSL lib directory not found: ${OPENSSL_LIB_DIR}")
endif()

message(STATUS "Using OpenSSL from: ${OPENSSL_ROOT_DIR}")

# Добавляем исходные файлы - используем правильные пути
file(GLOB SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

# Создаем shared library (DLL)
add_library(ScanerDLL SHARED ${SOURCES})

# Устанавливаем свойства для DLL
set_target_properties(ScanerDLL PROPERTIES
    OUTPUT_NAME "ScanerDLL"
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

# Добавляем include директории для target - используем CMAKE_CURRENT_SOURCE_DIR
target_include_directories(ScanerDLL PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include  # ← ИСПРАВЛЕНО!
    ${OPENSSL_INCLUDE_DIR}
)

# Добавляем директорию библиотек для линковки
target_link_directories(ScanerDLL PUBLIC ${OPENSSL_LIB_DIR})

# Линкуем с OpenSSL
target_link_libraries(ScanerDLL 
    libssl.lib
    libcrypto.lib
)

# Для Windows: экспорт символов
if(WIN32)
    target_compile_definitions(ScanerDLL PRIVATE ScanerDLL_EXPORTS)
endif()

# Установка каталога для установки
install(TARGETS ScanerDLL
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/ DESTINATION include)  # ← ИСПРАВЛЕНО!