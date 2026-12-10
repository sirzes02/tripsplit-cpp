file(GLOB_RECURSE TEST_SRC CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} *.cc)

add_executable(tripsplit_test ${TEST_SRC})
target_include_directories(tripsplit_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
# Absolute path, so the tests work from any working directory (./build/dev/test/tripsplit_test, ctest...)
target_compile_definitions(tripsplit_test PRIVATE TRIPSPLIT_MIGRATIONS_DIR="${PROJECT_SOURCE_DIR}/db/migrations")
target_link_libraries(tripsplit_test PRIVATE tripsplit_core)
target_compile_options(tripsplit_test PRIVATE ${TRIPSPLIT_WARNING_FLAGS})

ParseAndAddDrogonTests(tripsplit_test)

# API tests: every hurl/**/*.hurl file is a CTest test (api/<folder>/<name>, label "api"), so ctest and the Testing tab
# of an IDE run them too. They share a server of their own, started and stopped by the api_server fixture
# (scripts/api-server.sh) on TRIPSPLIT_API_TEST_PORT with an empty database in build/<preset>/api-test/, where its log
# stays. CTest adds the fixture when running only some of them. One at a time: some files count the rows they list.
find_program(HURL_EXECUTABLE hurl)

if(HURL_EXECUTABLE)
    set(TRIPSPLIT_API_TEST_PORT 5558 CACHE STRING "Port of the server the API tests in CTest start")
    set(API_SERVER_SCRIPT ${PROJECT_SOURCE_DIR}/scripts/api-server.sh)
    set(API_TEST_DIR ${CMAKE_BINARY_DIR}/api-test)

    add_test(NAME api_server_start
             COMMAND ${API_SERVER_SCRIPT} start --binary $<TARGET_FILE:${PROJECT_NAME}>
                     --port ${TRIPSPLIT_API_TEST_PORT} --dir ${API_TEST_DIR})
    add_test(NAME api_server_stop COMMAND ${API_SERVER_SCRIPT} stop --dir ${API_TEST_DIR})
    set_tests_properties(api_server_start PROPERTIES FIXTURES_SETUP api_server LABELS api)
    set_tests_properties(api_server_stop PROPERTIES FIXTURES_CLEANUP api_server LABELS api)

    file(GLOB_RECURSE HURL_FILES CONFIGURE_DEPENDS RELATIVE ${PROJECT_SOURCE_DIR}/hurl ${PROJECT_SOURCE_DIR}/hurl/*.hurl)

    # docs/openapi.json must be what the server generates (docs/adr/0014): ./scripts/openapi.sh updates it
    add_test(NAME api/openapi_up_to_date
             COMMAND ${PROJECT_SOURCE_DIR}/scripts/openapi.sh --check --host http://localhost:${TRIPSPLIT_API_TEST_PORT})
    set_tests_properties(api/openapi_up_to_date PROPERTIES FIXTURES_REQUIRED api_server RESOURCE_LOCK api_server
                                                           LABELS api)

    foreach(HURL_FILE IN LISTS HURL_FILES)
        string(REGEX REPLACE "\\.hurl$" "" TEST_NAME "api/${HURL_FILE}")
        add_test(NAME ${TEST_NAME}
                 COMMAND ${HURL_EXECUTABLE} --test --variables-file hurl/local.env
                         --variable host=http://localhost:${TRIPSPLIT_API_TEST_PORT} hurl/${HURL_FILE}
                 WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
        set_tests_properties(${TEST_NAME} PROPERTIES FIXTURES_REQUIRED api_server RESOURCE_LOCK api_server LABELS api)
    endforeach()
else()
    message(STATUS "hurl not found: the API tests (hurl/) are not added to CTest")
endif()
