cmake_minimum_required(VERSION 3.20)
project(GymManagement LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
endif()

# ---- core: phần xử lý, không dùng cin, không dùng Qt ----
# Bước sau chỉ cần thêm file .cpp vào danh sách này.
add_library(gym_core STATIC
    src/core/globals.cpp
    src/core/date_utils.cpp
)
target_include_directories(gym_core PUBLIC src/core)

# ---- bản console ----
add_executable(gym_console src/console/main.cpp)
target_link_libraries(gym_console PRIVATE gym_core)

# ---- test: mỗi bước một chương trình riêng ----
enable_testing()
add_executable(test_dates tests/test_dates.cpp)
target_link_libraries(test_dates PRIVATE gym_core)
add_test(NAME test_dates COMMAND test_dates)
