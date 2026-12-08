file(GLOB_RECURSE TEST_SRC CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} *.cc)

add_executable(tripsplit_test ${TEST_SRC})
target_include_directories(tripsplit_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
# Absolute path, so the tests work from any working directory (./build/dev/test/tripsplit_test, ctest...)
target_compile_definitions(tripsplit_test PRIVATE TRIPSPLIT_MIGRATIONS_DIR="${PROJECT_SOURCE_DIR}/db/migrations")
target_link_libraries(tripsplit_test PRIVATE tripsplit_core)
target_compile_options(tripsplit_test PRIVATE ${TRIPSPLIT_WARNING_FLAGS})

ParseAndAddDrogonTests(tripsplit_test)