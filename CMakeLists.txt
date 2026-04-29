cmake_minimum_required(VERSION 3.14)
project(OnlineQuizSystem CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)

include(FetchContent)
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.90.1
)
FetchContent_MakeAvailable(imgui)

set(IMGUI_DIR ${imgui_SOURCE_DIR})
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

set(SOURCES
    src/main.cpp
    src/core/QuestionBank.cpp
    src/core/Scoreboard.cpp
    src/core/Analytics.cpp
    src/core/SubmissionQueue.cpp
    src/threads/StudentThread.cpp
    src/threads/TimerThread.cpp
    src/threads/AdminThread.cpp
    src/gui/DashboardWindow.cpp
)

add_executable(quiz_system ${SOURCES} ${IMGUI_SOURCES})

target_include_directories(quiz_system PRIVATE
    src
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

target_link_libraries(quiz_system PRIVATE
    glfw
    OpenGL::GL
    pthread
    dl
)
