cmake_minimum_required(VERSION 3.16)

project(ToDo_List LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

# --- Консольная версия ---
add_executable(ToDo_List main.cpp
    task.h task.cpp
    tasklist.h tasklist.cpp
    pomodoro.h
    pomodoro.cpp
)

include(GNUInstallDirs)
install(TARGETS ToDo_List
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# --- Графическая версия (Qt Widgets) ---
# Необязательная: если Qt Widgets не найден, соберётся только консольная версия.
find_package(Qt6 COMPONENTS Widgets QUIET)
if(Qt6_FOUND)
    set(TODO_QT_WIDGETS Qt6::Widgets)
else()
    find_package(Qt5 COMPONENTS Widgets QUIET)
    if(Qt5_FOUND)
        set(TODO_QT_WIDGETS Qt5::Widgets)
    endif()
endif()

if(TODO_QT_WIDGETS)
    set(CMAKE_AUTOMOC ON)

    add_executable(ToDo_List_GUI WIN32
        gui_main.cpp
        mainwindow.h mainwindow.cpp
        task.h task.cpp
        tasklist.h tasklist.cpp)
    target_link_libraries(ToDo_List_GUI PRIVATE ${TODO_QT_WIDGETS})
else()
    message(STATUS "Qt Widgets не найден: графическая версия пропущена, консольная собирается")
endif()
