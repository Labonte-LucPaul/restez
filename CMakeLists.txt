cmake_minimum_required(VERSION 4.2)
project(restez VERSION 1.0.0 LANGUAGES CXX)

set(APP_TEST "${PROJECT_NAME}App")
set(UNIT_TESTS "${PROJECT_NAME}_test")

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

#include("./cmake/generatedoc.cmake")

include(FetchContent)
FetchContent_Declare(
        log4lib
        GIT_REPOSITORY https://github.com/Labonte-LucPaul/log4lib.git
        GIT_TAG v1.1.0
)
FetchContent_MakeAvailable(log4lib)

if (CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    #prevent having GTest in the deb package
    set(INSTALL_GTEST OFF CACHE INTERNAL "")
    set(INSTALL_GMOCK OFF CACHE INTERNAL "")
    FetchContent_Declare(
            gtest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.17.0
    )
    FetchContent_MakeAvailable(gtest)
endif ()

include_directories(./include)


set(SRC
        src/request_parser/url.cpp
        src/request_parser/parse_http.cpp
        src/net/client_handler.cpp
        src/net/event_loop.cpp
        src/net/server.cpp
        src/net/server.hpp
        src/net/reusable_port_listener.cpp
        src/net/serve.cpp
        src/request_parser/serialize_http_response.cpp
        src/request_parser/serialize_http_response.hpp
        src/api/api_dispatcher.cpp
        src/request_parser/extract_content_length.cpp
        src/request_parser/extract_content_length.hpp
        src/request_parser/get_header_field_value.cpp
        src/request_parser/get_header_field_value.hpp
        src/request_parser/keep_alive.cpp
        src/request_parser/keep_alive.hpp
        src/middleware/next.cpp
        src/middleware/next.hpp
        src/middleware/middleware.cpp
        src/api/api.cpp
        include/restez/api.hpp
        src/api/api_group_impl.cpp
        src/api/api_group_impl.hpp
)

set(SRC_APP
        ${SRC}
)

set(TEST
        ${SRC}
        tests/dummy.cpp
        tests/uri_test.cpp
        tests/parse_http_test.cpp
        tests/api_dispatcher_test.cpp
        tests/extract_content_length_test.cpp
        tests/keep_alive_test.cpp
        tests/get_header_field_value_test.cpp
        tests/serialize_http_response_test.cpp
        tests/method_parser_test.cpp
        tests/string_manip_test.cpp
)

add_executable(${APP_TEST} ${SRC_APP} main.cpp)
target_link_libraries(${APP_TEST} PUBLIC log4lib::log4lib)
target_compile_options(${APP_TEST} PRIVATE -g -O0 -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Wpedantic)
target_link_options(${APP_TEST} PRIVATE -fsanitize=address,undefined)

add_library(${PROJECT_NAME} SHARED
        #        include/restez/api_dispatcher.hpp
        #        include/restez/http_methods.h
        #        include/restez/http_request.h
        #        include/restez/http_response.hpp
        #        include/restez/http_status_codes.h
        #        include/restez/middleware.hpp
        #        include/restez/serve.hpp
        #        include/restez/url.hpp

        ${SRC}
)
add_library(${PROJECT_NAME}::${PROJECT_NAME} ALIAS ${PROJECT_NAME})

set(${PROJECT_NAME}_LIBS
        log4lib::log4lib
)
# Change PRIVATE to PUBLIC in target_link_libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
        "$<LINK_LIBRARY:WHOLE_ARCHIVE,${${PROJECT_NAME}_LIBS}>"
)

target_include_directories(${PROJECT_NAME} PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic -O3)

set_target_properties(${PROJECT_NAME} PROPERTIES LINKER_LANGUAGE CXX)

if (CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    enable_testing()
    include(GoogleTest)
    add_executable(${UNIT_TESTS} ${TEST})
    gtest_discover_tests(${UNIT_TESTS})
    target_link_libraries(${UNIT_TESTS} PRIVATE GTest::gtest_main GTest::gmock ${${PROJECT_NAME}_LIBS})
    target_compile_options(${UNIT_TESTS} PRIVATE -Wall -Wpedantic -fsanitize=thread -g -O0)
    target_link_options(${UNIT_TESTS} PRIVATE -fsanitize=thread)
    include("./cmake/generate_deb.cmake")

    set_target_properties(
            ${PROJECT_NAME}
            ${APP_TEST}
            ${PROJECT_NAME}_test
            PROPERTIES COMPILE_WARNING_AS_ERROR ON
    )
endif ()
