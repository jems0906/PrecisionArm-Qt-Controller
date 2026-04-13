find_package(Qt6 6.4 REQUIRED COMPONENTS Core Test)

qt_add_executable(test_kinematics
    test_kinematics.cpp
    ../src/kinematics.cpp
)

target_include_directories(test_kinematics PRIVATE ../src)

target_link_libraries(test_kinematics PRIVATE
    Qt6::Core
    Qt6::Test
)

add_test(NAME test_kinematics COMMAND test_kinematics)

qt_add_executable(test_pathplanner
    test_pathplanner.cpp
    ../src/pathplanner.cpp
)

target_include_directories(test_pathplanner PRIVATE ../src)

target_link_libraries(test_pathplanner PRIVATE
    Qt6::Core
    Qt6::Test
)

add_test(NAME test_pathplanner COMMAND test_pathplanner)

qt_add_executable(test_collisiondetector
    test_collisiondetector.cpp
    ../src/collisiondetector.cpp
)

target_include_directories(test_collisiondetector PRIVATE ../src)

target_link_libraries(test_collisiondetector PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Test
)

add_test(NAME test_collisiondetector COMMAND test_collisiondetector)

qt_add_executable(test_robotarmcontroller
    test_robotarmcontroller.cpp
    ../src/robotarmcontroller.cpp
    ../src/kinematics.cpp
    ../src/pathplanner.cpp
    ../src/collisiondetector.cpp
)

target_include_directories(test_robotarmcontroller PRIVATE ../src)

target_link_libraries(test_robotarmcontroller PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Test
)

add_test(NAME test_robotarmcontroller COMMAND test_robotarmcontroller)
