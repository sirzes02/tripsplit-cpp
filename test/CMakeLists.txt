file(GLOB_RECURSE TEST_SRC CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} *.cc)

add_executable(tripsplit_test ${TEST_SRC})
target_include_directories(tripsplit_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(tripsplit_test PRIVATE tripsplit_core)
target_compile_options(tripsplit_test PRIVATE ${TRIPSPLIT_WARNING_FLAGS})

ParseAndAddDrogonTests(tripsplit_test)