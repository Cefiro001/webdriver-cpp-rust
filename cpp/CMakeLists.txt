cmake_minimum_required(VERSION 3.25)

project(cppwebdriver
    VERSION 0.1.0
    LANGUAGES CXX
)

option(CPPWEBDRIVER_BUILD_EXAMPLES "Build cppwebdriver examples" ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(cppwebdriver STATIC
    src/webdriver.cpp
)

add_library(cppwebdriver::cppwebdriver ALIAS cppwebdriver)

target_include_directories(cppwebdriver
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(WIN32)
    target_compile_definitions(cppwebdriver
        PRIVATE
            UNICODE
            _UNICODE
            NOMINMAX
    )

    target_link_libraries(cppwebdriver
        PUBLIC
            Ws2_32
            Iphlpapi
            Advapi32
            ntdll
    )
else()
    find_package(Threads REQUIRED)

    target_link_libraries(cppwebdriver
        PUBLIC
            Threads::Threads
    )
endif()

if(CPPWEBDRIVER_BUILD_EXAMPLES)
    add_executable(webdriver_basic_sample
        examples/basic_sample.cpp
    )

    target_link_libraries(webdriver_basic_sample
        PRIVATE
            cppwebdriver::cppwebdriver
    )

    if(WIN32)
        target_compile_definitions(webdriver_basic_sample
            PRIVATE
                UNICODE
                _UNICODE
                NOMINMAX
        )
    endif()
endif()

if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
    if(BUILD_TESTING)
        add_executable(webdriver_log_file_test tests/log_file_test.cpp)
        target_link_libraries(webdriver_log_file_test PRIVATE cppwebdriver::cppwebdriver)
        add_test(NAME webdriver_log_file COMMAND webdriver_log_file_test)
    endif()
endif()
