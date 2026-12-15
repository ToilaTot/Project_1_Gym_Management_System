cmake_minimum_required(VERSION 3.20)
project(GymManagement LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
    # Link tĩnh runtime của g++: tránh nạp nhầm libstdc++-6.dll của bản MinGW khác trong PATH
    # (std::filesystem cần symbol mới, bản cũ báo lỗi 0xc0000139).
    add_link_options(-static-libstdc++ -static-libgcc)
endif()

# ---- core: phần xử lý, không dùng cin, không dùng Qt ----
# Bước sau chỉ cần thêm file .cpp vào danh sách này.
add_library(gym_core STATIC
    src/core/globals.cpp
    src/core/date_utils.cpp
    src/core/registrations.cpp
    src/core/customers.cpp
    src/core/renewal.cpp
    src/core/exercises.cpp
    src/core/storage.cpp
    src/core/auth.cpp
)
target_include_directories(gym_core PUBLIC src/core)

# ---- phần console (nhập/in); menus sẽ thêm vào đây ----
add_library(gym_console_lib STATIC
    src/console/input.cpp
    src/console/menus.cpp
)
target_include_directories(gym_console_lib PUBLIC src/console)
target_link_libraries(gym_console_lib PUBLIC gym_core)

add_executable(gym_console src/console/main.cpp)
target_link_libraries(gym_console PRIVATE gym_console_lib)

# ---- test: mỗi bước một chương trình riêng ----
enable_testing()

add_executable(test_dates tests/test_dates.cpp)
target_link_libraries(test_dates PRIVATE gym_core)
add_test(NAME test_dates COMMAND test_dates)

add_executable(test_input tests/test_input.cpp)
target_link_libraries(test_input PRIVATE gym_console_lib)
add_test(NAME test_input COMMAND test_input)
set_tests_properties(test_input PROPERTIES TIMEOUT 10)

add_executable(test_prefix tests/test_prefix.cpp)
target_link_libraries(test_prefix PRIVATE gym_core)
add_test(NAME test_prefix COMMAND test_prefix)

add_executable(test_customers tests/test_customers.cpp)
target_link_libraries(test_customers PRIVATE gym_console_lib)
add_test(NAME test_customers COMMAND test_customers)

add_executable(test_renewal tests/test_renewal.cpp)
target_link_libraries(test_renewal PRIVATE gym_console_lib)
add_test(NAME test_renewal COMMAND test_renewal)
set_tests_properties(test_renewal PROPERTIES TIMEOUT 10)

add_executable(test_exercises tests/test_exercises.cpp)
target_link_libraries(test_exercises PRIVATE gym_console_lib)
add_test(NAME test_exercises COMMAND test_exercises)

add_executable(test_storage tests/test_storage.cpp)
target_link_libraries(test_storage PRIVATE gym_console_lib)
add_test(NAME test_storage COMMAND test_storage)
set_tests_properties(test_storage PROPERTIES TIMEOUT 10)

# ---- công cụ sinh dữ liệu mẫu (không chạy trong ctest) ----
add_executable(gen_sample_data tools/gen_sample_data.cpp)
target_link_libraries(gen_sample_data PRIVATE gym_core)

add_executable(test_cancel tests/test_cancel.cpp)
target_link_libraries(test_cancel PRIVATE gym_console_lib)
add_test(NAME test_cancel COMMAND test_cancel)
set_tests_properties(test_cancel PROPERTIES TIMEOUT 10)
