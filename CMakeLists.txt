cmake_minimum_required(VERSION 3.20)
project(GymManagement LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
endif()

# Link tĩnh runtime của g++ cho các chương trình console và test: tránh nạp nhầm
# libstdc++-6.dll của bản MinGW khác trong PATH (std::filesystem cần symbol mới,
# bản cũ báo lỗi 0xc0000139). KHÔNG dùng cho gym_gui: Qt là DLL dùng chung runtime
# với chương trình, nên gym_gui dùng libstdc++-6.dll do windeployqt chép vào cạnh exe.
function(gym_static_runtime target)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_link_options(${target} PRIVATE -static-libstdc++ -static-libgcc)
    endif()
endfunction()

# ---- core: phần xử lý, không dùng cin, không dùng Qt ----
add_library(gym_core STATIC
    src/core/globals.cpp
    src/core/date_utils.cpp
    src/core/registrations.cpp
    src/core/customers.cpp
    src/core/renewal.cpp
    src/core/exercises.cpp
    src/core/storage.cpp
    src/core/auth.cpp
    src/core/accounts.cpp
    src/core/packages.cpp
    src/core/statistics.cpp
)
target_include_directories(gym_core PUBLIC src/core)

# ---- phần console (nhập/in) ----
add_library(gym_console_lib STATIC
    src/console/input.cpp
    src/console/menus.cpp
)
target_include_directories(gym_console_lib PUBLIC src/console)
target_link_libraries(gym_console_lib PUBLIC gym_core)

add_executable(gym_console src/console/main.cpp)
target_link_libraries(gym_console PRIVATE gym_console_lib)
gym_static_runtime(gym_console)

# ---- test: mỗi bước một chương trình riêng ----
enable_testing()

# gym_test(tên thư_viện [timeout giây])
function(gym_test name lib)
    add_executable(${name} tests/${name}.cpp)
    target_link_libraries(${name} PRIVATE ${lib})
    gym_static_runtime(${name})
    add_test(NAME ${name} COMMAND ${name})
    if(ARGC GREATER 2)
        set_tests_properties(${name} PROPERTIES TIMEOUT ${ARGV2})
    endif()
endfunction()

gym_test(test_dates     gym_core)
gym_test(test_input     gym_console_lib 10)
gym_test(test_prefix    gym_console_lib)
gym_test(test_customers gym_console_lib)
gym_test(test_renewal   gym_console_lib 10)
gym_test(test_exercises gym_console_lib)
gym_test(test_storage   gym_console_lib 10)
gym_test(test_cancel    gym_console_lib 10)
gym_test(test_admin     gym_console_lib 10)

# ---- công cụ sinh dữ liệu mẫu (không chạy trong ctest) ----
add_executable(gen_sample_data tools/gen_sample_data.cpp)
target_link_libraries(gen_sample_data PRIVATE gym_core)
gym_static_runtime(gen_sample_data)

# ---- giao diện Qt (giai đoạn B): chỉ dùng gym_core, không dùng src/console ----
set(GYM_QT_DIR "C:/Qt/6.12.1/mingw_64" CACHE PATH "Thư mục cài Qt 6 (bản MinGW 64-bit)")
list(APPEND CMAKE_PREFIX_PATH "${GYM_QT_DIR}")
find_package(Qt6 QUIET COMPONENTS Widgets)

if(Qt6_FOUND)
    set(CMAKE_AUTOMOC ON)

    # Mọi phần giao diện trừ main.cpp, để test dùng lại được.
    add_library(gym_gui_lib STATIC
        src/gui/customer_dialog.cpp
        src/gui/customer_dialog.h
        src/gui/customers_page.cpp
        src/gui/customers_page.h
        src/gui/date_format.cpp
        src/gui/date_format.h
        src/gui/gui_app.cpp
        src/gui/gui_app.h
        src/gui/login_window.cpp
        src/gui/login_window.h
        src/gui/main_window.cpp
        src/gui/main_window.h
        src/gui/expiry_delegate.cpp
        src/gui/expiry_delegate.h
        src/gui/dialogs.cpp
        src/gui/dialogs.h
        src/gui/page_base.h
        src/gui/renew_page.cpp
        src/gui/renew_page.h
        src/gui/expiring_page.cpp
        src/gui/expiring_page.h
        src/gui/my_info_page.cpp
        src/gui/my_info_page.h
        src/gui/review_page.cpp
        src/gui/review_page.h
        src/gui/send_request_page.cpp
        src/gui/send_request_page.h
        src/gui/sidebar.cpp
        src/gui/sidebar.h
        src/gui/text_utils.cpp
        src/gui/text_utils.h
        src/gui/change_password_page.cpp
        src/gui/change_password_page.h
        src/gui/exercise_dialog.cpp
        src/gui/exercise_dialog.h
        src/gui/exercises_page.cpp
        src/gui/exercises_page.h
        src/gui/stats_page.cpp
        src/gui/stats_page.h
        src/gui/suggest_page.cpp
        src/gui/suggest_page.h
        src/gui/admin_table.h
        src/gui/combo_box.h
        src/gui/form_dialog.cpp
        src/gui/form_dialog.h
        src/gui/accounts_page.cpp
        src/gui/accounts_page.h
        src/gui/packages_page.cpp
        src/gui/packages_page.h
        src/gui/queue_panel.cpp
        src/gui/queue_panel.h
        src/gui/statistics_page.cpp
        src/gui/statistics_page.h
    )
    target_include_directories(gym_gui_lib PUBLIC src/gui)
    target_link_libraries(gym_gui_lib PUBLIC gym_core Qt6::Widgets)
    # style.qss nhúng vào thư viện (Qt 6 tự khởi tạo resource của thư viện tĩnh),
    # nên cả gym_gui và test_gui đều đọc được ":/style.qss".
    qt_add_resources(gym_gui_lib "gym_gui_resources"
        PREFIX "/"
        BASE resources
        FILES resources/style.qss resources/arrow_down.png
    )

    add_executable(gym_gui WIN32 src/gui/main.cpp)
    target_link_libraries(gym_gui PRIVATE gym_gui_lib)

    # Chép DLL của Qt (và runtime g++ libstdc++-6.dll, libgcc_s_seh-1.dll,
    # libwinpthread-1.dll) vào cạnh gym_gui.exe để chạy được mà không phụ thuộc PATH.
    if(WIN32)
        find_program(GYM_WINDEPLOYQT windeployqt HINTS "${GYM_QT_DIR}/bin" NO_DEFAULT_PATH)
        if(GYM_WINDEPLOYQT)
            add_custom_command(TARGET gym_gui POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E env "PATH=${GYM_QT_DIR}/bin"
                        "${GYM_WINDEPLOYQT}" --no-translations --no-system-d3d-compiler
                        --no-system-dxc-compiler --no-opengl-sw --compiler-runtime --verbose 0
                        "$<TARGET_FILE:gym_gui>"
                COMMENT "windeployqt: chep DLL cua Qt vao canh gym_gui.exe"
                VERBATIM
            )
        else()
            message(WARNING "Không tìm thấy windeployqt trong ${GYM_QT_DIR}/bin; gym_gui.exe cần Qt trong PATH")
        endif()
    endif()

    # Test phần gui. Không link tĩnh runtime vì dùng Qt; chạy được nhờ DLL Qt và runtime g++
    # mà windeployqt đã chép vào cùng thư mục build khi dựng gym_gui. Chạy với platform
    # "offscreen" (chép thêm qoffscreen.dll) nên cửa sổ không hiện lên màn hình.
    # Mọi test gui đều chạy trong tiến trình riêng, không giả lập phím hay chuột trên máy người dùng.
    function(gym_qt_test name)
        add_executable(${name} tests/${name}.cpp)
        target_link_libraries(${name} PRIVATE gym_gui_lib)
        add_dependencies(${name} gym_gui)
        add_custom_command(TARGET ${name} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:${name}>/platforms"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "${GYM_QT_DIR}/plugins/platforms/qoffscreen.dll"
                    "$<TARGET_FILE_DIR:${name}>/platforms/"
            VERBATIM
        )
        add_test(NAME ${name} COMMAND ${name})
        set_tests_properties(${name} PROPERTIES TIMEOUT 30
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QPA_FONTDIR=C:/Windows/Fonts")
    endfunction()
    gym_qt_test(test_gui)
    gym_qt_test(test_gui_pages)
    gym_qt_test(test_gui_requests)
    gym_qt_test(test_gui_tools)
    gym_qt_test(test_gui_admin)

    # Chụp ảnh các màn hình cho báo cáo (B7): chạy tay với GYM_SHOT_DIR, không nằm trong ctest.
    add_executable(shot_gui tests/shot_gui.cpp)
    target_link_libraries(shot_gui PRIVATE gym_gui_lib)
    add_dependencies(shot_gui test_gui)   # test_gui chép qoffscreen.dll vào thư mục build
else()
    message(STATUS "Không tìm thấy Qt 6 Widgets (GYM_QT_DIR = ${GYM_QT_DIR}): bỏ qua gym_gui")
endif()
