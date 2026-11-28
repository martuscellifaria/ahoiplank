find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick)

add_library(ColorPicker STATIC
    src/ColorPicker.cpp
    include/ColorPicker/ColorPicker.h
)
set_target_properties(ColorPicker PROPERTIES AUTOMOC ON AUTOUIC ON AUTORCC ON)
target_link_libraries(ColorPicker
    ahoicpp_externals
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    GeneralConfig
)
target_compile_features(ColorPicker PUBLIC cxx_std_23)
target_include_directories(ColorPicker PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include/ColorPicker
    ${CMAKE_CURRENT_SOURCE_DIR}/../GeneralConfig/include/GeneralConfig
)
