cmake_minimum_required(VERSION 3.21)
project(HostelAccommodationManagementSystem VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt 6 Widgets builds the desktop interface; authentication hashing uses QCryptographicHash.
find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Widgets Network PrintSupport Concurrent)
qt_standard_project_setup()

# Connector/C++ 8.3+ ships a CMake package named mysql-concpp.
# Set MYSQL_CONCPP_DIR in Qt Creator to the folder containing
# mysql-concpp-config.cmake if CMake cannot discover it automatically.
set(MYSQL_CONCPP_DIR "" CACHE PATH "Root directory of MySQL Connector/C++")
if(MYSQL_CONCPP_DIR)
    set(mysql-concpp_DIR "${MYSQL_CONCPP_DIR}" CACHE PATH
        "MySQL Connector/C++ CMake package directory" FORCE)
endif()
find_package(mysql-concpp CONFIG REQUIRED)

# Connector/C++ package exports can differ between distributions. Fail with a
# useful diagnostic instead of an opaque target_link_libraries error.
if(TARGET mysql::concpp-jdbc)
    set(HOSTEL_MYSQL_JDBC_TARGET mysql::concpp-jdbc)
elseif(TARGET mysql-concpp::jdbc)
    set(HOSTEL_MYSQL_JDBC_TARGET mysql-concpp::jdbc)
elseif(TARGET mysql::concpp)
    set(HOSTEL_MYSQL_JDBC_TARGET mysql::concpp)
else()
    message(FATAL_ERROR
        "MySQL Connector/C++ was found, but no supported JDBC CMake target was exported. "
        "Expected mysql::concpp-jdbc, mysql-concpp::jdbc, or mysql::concpp. "
        "Check MYSQL_CONCPP_DIR points to the folder containing mysql-concpp-config.cmake.")
endif()

qt_add_executable(HostelManagementSystem
    src/main.cpp
    src/models/AttendanceTableModel.cpp
    src/auth/AuthDialog.cpp
    src/common/PasswordHasher.cpp
    src/database/DatabaseConfig.cpp
    src/database/DatabaseManager.cpp
    src/repositories/AllocationRepository.cpp
    src/repositories/AttendanceRepository.cpp
    src/repositories/ComplaintRepository.cpp
    src/repositories/LeaveRepository.cpp
    src/repositories/PaymentRepository.cpp
    src/repositories/RoomRepository.cpp
    src/repositories/StudentRepository.cpp
    src/repositories/UserRepository.cpp
    src/repositories/VisitorRepository.cpp
    src/services/AllocationService.cpp
    src/services/AttendanceService.cpp
    src/services/AuthenticationService.cpp
    src/services/ComplaintService.cpp
    src/services/DashboardService.cpp
    src/services/LeaveService.cpp
    src/services/PaymentService.cpp
    src/services/RoomService.cpp
    src/services/StudentService.cpp
    src/services/VisitorService.cpp
    src/repositories/AcademicRepository.cpp
    src/services/AcademicService.cpp
    src/services/EmailService.cpp
    src/ui/StarterWindow.cpp
    src/ui/StudentPortalWindow.cpp
    include/auth/AuthDialog.h
    include/auth/UserSession.h
    include/academic/AcademicCalculator.h
    include/common/PasswordHasher.h
    include/common/Session.h
    include/common/Types.h
    include/database/DatabaseConfig.h
    include/database/DatabaseManager.h
    include/database/DatabaseTask.h
    include/database/Transaction.h
    include/models/AcademicRecord.h
    include/models/Allocation.h
    include/models/AttendanceRecord.h
    include/models/AttendanceTableModel.h
    include/models/Complaint.h
    include/models/FeeCharge.h
    include/models/LeaveRequest.h
    include/models/Payment.h
    include/models/Room.h
    include/models/Student.h
    include/models/User.h
    include/models/Visitor.h
    include/repositories/AcademicRepository.h
    include/repositories/AllocationRepository.h
    include/repositories/AttendanceRepository.h
    include/repositories/ComplaintRepository.h
    include/repositories/LeaveRepository.h
    include/repositories/PaymentRepository.h
    include/repositories/RoomRepository.h
    include/repositories/StudentRepository.h
    include/repositories/UserRepository.h
    include/repositories/VisitorRepository.h
    include/services/AcademicService.h
    include/services/AllocationService.h
    include/services/AttendanceService.h
    include/services/AuthenticationService.h
    include/services/ComplaintService.h
    include/services/DashboardService.h
    include/services/EmailService.h
    include/services/LeaveService.h
    include/services/PaymentService.h
    include/services/RoomService.h
    include/services/StudentService.h
    include/services/VisitorService.h
    include/ui/StudentPortalWindow.h
    include/ui/StarterWindow.h
)

target_include_directories(HostelManagementSystem PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

if(MSVC)
    target_compile_options(HostelManagementSystem PRIVATE /utf-8)
endif()

target_link_libraries(HostelManagementSystem PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::PrintSupport
    Qt6::Concurrent
    ${HOSTEL_MYSQL_JDBC_TARGET}
)

# Create a safe example config beside the executable only when one is absent.
# Never copy a real source-tree database.ini into build output automatically.
add_custom_command(TARGET HostelManagementSystem POST_BUILD
    COMMAND "${CMAKE_COMMAND}"
            -DDEST_DIR="$<TARGET_FILE_DIR:HostelManagementSystem>"
            -DEXAMPLE_FILE="${CMAKE_CURRENT_SOURCE_DIR}/config/database.example.ini"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/CopyDatabaseConfig.cmake"
    COMMENT "Ensuring an example database configuration exists beside the application"
)

# A build target linked against the dynamic Connector/C++ package still needs
# the connector and its runtime dependencies next to the executable on Windows.
if(WIN32 AND MYSQL_CONCPP_RUNTIME_LIBRARY_DIR)
    file(GLOB HOSTEL_MYSQL_RUNTIME_DLLS
        "${MYSQL_CONCPP_RUNTIME_LIBRARY_DIR}/*.dll"
    )
    if(HOSTEL_MYSQL_RUNTIME_DLLS)
        add_custom_target(HostelManagementSystem_mysql_runtime ALL
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    ${HOSTEL_MYSQL_RUNTIME_DLLS}
                    "$<TARGET_FILE_DIR:HostelManagementSystem>"
            COMMENT "Copying MySQL Connector/C++ runtime DLLs beside the application"
            DEPENDS HostelManagementSystem
            VERBATIM
        )
    endif()
endif()

# windeployqt copies the Qt DLLs and plugins required to run this GUI outside
# Qt Creator. Keep it in the default build so a fresh executable is runnable.
if(WIN32)
    get_filename_component(HOSTEL_QT_CMAKE_DIR "${Qt6_DIR}" ABSOLUTE)
    get_filename_component(HOSTEL_QT_CMAKE_PARENT "${HOSTEL_QT_CMAKE_DIR}/.." ABSOLUTE)
    get_filename_component(HOSTEL_QT_LIB_DIR "${HOSTEL_QT_CMAKE_PARENT}/.." ABSOLUTE)
    get_filename_component(HOSTEL_QT_ROOT_DIR "${HOSTEL_QT_LIB_DIR}/.." ABSOLUTE)
    set(HOSTEL_WINDEPLOYQT "${HOSTEL_QT_ROOT_DIR}/bin/windeployqt.exe")
    if(EXISTS "${HOSTEL_WINDEPLOYQT}")
        add_custom_target(HostelManagementSystem_qt_runtime ALL
            COMMAND "${HOSTEL_WINDEPLOYQT}" --release "$<TARGET_FILE:HostelManagementSystem>"
            COMMENT "Deploying Qt runtime libraries and plugins beside the application"
            DEPENDS HostelManagementSystem
            VERBATIM
        )
    endif()
endif()

set_target_properties(HostelManagementSystem PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

# Offline unit test target for shared password hashing implementation
enable_testing()
add_executable(hostel_password_hasher_tests
    tests/password_hasher_tests.cpp
    src/common/PasswordHasher.cpp
    include/common/PasswordHasher.h
)

target_include_directories(hostel_password_hasher_tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(hostel_password_hasher_tests PRIVATE
    Qt6::Core
    Qt6::Network
)

add_test(NAME password_hasher_tests COMMAND hostel_password_hasher_tests)

# Fast, database-independent regression tests for role permissions and academic calculations.
add_executable(hostel_authorization_academic_tests
    tests/authorization_and_academic_tests.cpp
    src/models/AttendanceTableModel.cpp
    include/models/AttendanceTableModel.h
)
target_include_directories(hostel_authorization_academic_tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_link_libraries(hostel_authorization_academic_tests PRIVATE Qt6::Core Qt6::Gui)
add_test(NAME authorization_academic_tests COMMAND hostel_authorization_academic_tests)

# Automated workflow, validation, and domain calculation unit tests
add_executable(hostel_workflow_validation_tests
    tests/workflow_and_validation_tests.cpp
    src/common/PasswordHasher.cpp
    include/common/PasswordHasher.h
)
target_include_directories(hostel_workflow_validation_tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_link_libraries(hostel_workflow_validation_tests PRIVATE Qt6::Core Qt6::Network)
add_test(NAME workflow_validation_tests COMMAND hostel_workflow_validation_tests)


# Reproducible packaging (CPack ZIP/TGZ). Runtime deployment of Qt and MySQL
# Connector DLLs is toolchain-specific; use the deployment instructions in docs.
include(GNUInstallDirs)
install(TARGETS HostelManagementSystem
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    BUNDLE DESTINATION .
)
install(FILES config/database.example.ini
    DESTINATION ${CMAKE_INSTALL_BINDIR}
    RENAME database.ini.example
)
set(CPACK_PACKAGE_NAME "HostelAccommodationManagementSystem")
set(CPACK_PACKAGE_VENDOR "Hostel Accommodation Management System Project")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Qt/C++ hostel accommodation management desktop application")
set(CPACK_GENERATOR "ZIP")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "HostelAccommodationManagementSystem")
include(CPack)
