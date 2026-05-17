cmake_minimum_required(VERSION 3.10)
project(InteractiveBook CXX)

# Устанавливаем стандарт C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Определяем имя исполняемого файла
set(TARGET_NAME "interactive_book")

# ВАЖНО: Отключаем CMake проверки, которые могут мешать
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# Настройки для статической компиляции в MinGW
if(MINGW)
    # Флаги компиляции
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -static")
    
    # Исправленный порядок линковки для статической сборки
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static -Wl,-Bstatic")
    
    # Явно указываем статические библиотеки
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -lstdc++ -lgcc -lgcc_eh -lpthread")
    
    # Для полной статической сборки (все включено)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-Bdynamic")
    
    # Отключаем экспорт всех символов (уменьшает размер)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,--exclude-all-symbols")
    
    # Оптимизация размера для релизной версии
    set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} -s")
endif()

# Добавляем определение для Windows
if(WIN32)
    add_definitions(-DWIN32_LEAN_AND_MEAN)
    # Явно линкуем с системными библиотеками
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32")
endif()

# Указываем директории с заголовочными файлами
include_directories(include)

# Указываем исходные файлы
set(SOURCES
    main.cpp
    src/console_utils.cpp
    src/utf8_utils.cpp
    src/story_types.cpp
    src/content_source.cpp
    src/content_creator.cpp
    src/game_manager.cpp
)

# Проверяем существование файлов (опционально, для отладки)
foreach(source_file ${SOURCES})
    if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${source_file})
        message(WARNING "Файл не найден: ${source_file}")
    endif()
endforeach()

# Создаем исполняемый файл
add_executable(${TARGET_NAME} ${SOURCES})

# Явно указываем, что линкуемся со стандартной библиотекой
target_link_libraries(${TARGET_NAME} PRIVATE 
    stdc++ 
    gcc
    mingw32
)

# Настройки для разных конфигураций сборки
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -D_DEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG -fdata-sections -ffunction-sections")

# Создаем директорию для результатов (опционально)
add_custom_target(create_results_dir ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/results
    COMMENT "Создание директории для результатов"
)

# Сообщение о успешной конфигурации

# Копирование ресурсов в директорию с исполняемым файлом
add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/templates
        $<TARGET_FILE_DIR:${TARGET_NAME}>/templates
    COMMENT "Копирование папки templates в директорию с исполняемым файлом"
)

add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/stories_utf8
        $<TARGET_FILE_DIR:${TARGET_NAME}>/stories_utf8
    COMMENT "Копирование папки stories_utf8 в директорию с исполняемым файлом"
)

# Альтернативный вариант: копирование только если папки существуют
add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/templates
        $<TARGET_FILE_DIR:${TARGET_NAME}>/templates
    COMMENT "Копирование папки templates (если изменилась)"
)

add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/stories_utf8
        $<TARGET_FILE_DIR:${TARGET_NAME}>/stories_utf8
    COMMENT "Копирование папки stories_utf8 (если изменилась)"
)

message(STATUS "========================================")
message(STATUS "Проект настроен для статической компиляции под MinGW64")
message(STATUS "Исполняемый файл: ${TARGET_NAME}${CMAKE_EXECUTABLE_SUFFIX}")
message(STATUS "Количество исходных файлов: ${SOURCES}")
message(STATUS "Директория сборки: ${CMAKE_BINARY_DIR}")
message(STATUS "========================================")