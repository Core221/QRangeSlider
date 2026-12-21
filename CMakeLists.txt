cmake_minimum_required(VERSION 3.16)
project(QRangeSlider VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

option(QRANGESLIDER_BUILD_EXAMPLES "Build the visual demo application" ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_library(QRangeSlider STATIC
    include/range_slider.hpp
    include/range_slider_style.hpp
    src/range_slider.cpp
    src/range_slider_style.cpp
)

target_include_directories(QRangeSlider
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(QRangeSlider PUBLIC Qt6::Widgets)

if(QRANGESLIDER_BUILD_EXAMPLES)
    add_executable(QRangeSliderDemo examples/demo.cpp)
    target_link_libraries(QRangeSliderDemo PRIVATE QRangeSlider)

endif()


option(QRANGESLIDER_BUILD_TESTS "Build unit tests" ON)

if(QRANGESLIDER_BUILD_TESTS)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    if(APPLE)
        foreach(target Qt6::Gui Qt6::Widgets)
            if(TARGET ${target})
                get_target_property(libs ${target} INTERFACE_LINK_LIBRARIES)
                if(libs)
                    list(FILTER libs EXCLUDE REGEX "AGL")
                    set_target_properties(${target} PROPERTIES INTERFACE_LINK_LIBRARIES "${libs}")
                endif()
            endif()
        endforeach()
    endif()

    enable_testing()
    add_executable(test_range_slider tests/test_range_slider.cpp)
    target_link_libraries(test_range_slider PRIVATE QRangeSlider Qt6::Test)
    add_test(NAME RangeSliderTests COMMAND test_range_slider)
endif()
