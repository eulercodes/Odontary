find_package(GTest QUIET)
if(NOT GTest_FOUND)
    include(FetchContent)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
        URL_HASH SHA256=1f357c27ca988c3f7c6b4bf68a9395005ac6761f034046e9dde0896e3aba00e4)
    FetchContent_MakeAvailable(googletest)
endif()

find_package(Qt6 REQUIRED COMPONENTS Test)

add_executable(odontary_tests
    main.cpp
    TestSupport.cpp
    unit/HashingTest.cpp
    unit/DatabaseTest.cpp
    unit/QualityTest.cpp
    unit/ToothTest.cpp
    unit/GeometryTest.cpp
    unit/AnnotationValidationTest.cpp
    unit/ImageAdjustmentsTest.cpp
    unit/WorkflowDomainTest.cpp
    integration/ProjectTest.cpp
    integration/ImportTest.cpp
    integration/AnnotationRepositoryTest.cpp
    integration/AnnotationServiceTest.cpp
    integration/ReviewServiceTest.cpp
    integration/DicomImportTest.cpp
    gui/MainWindowTest.cpp
    gui/AnnotationUiTest.cpp
    gui/MainWindowAnnotationTest.cpp
    gui/ReviewWorkflowUiTest.cpp
)
target_include_directories(odontary_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(odontary_tests PRIVATE odontary_ui GTest::gtest Qt6::Test)
odontary_warnings(odontary_tests)

include(GoogleTest)
add_test(NAME odontary_tests COMMAND odontary_tests)
set_tests_properties(odontary_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_test(NAME odontary_version COMMAND odontary --version)
set_tests_properties(odontary_version PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
