find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick)

add_library(ThemePicker STATIC
    src/ThemePicker.cpp
    include/ThemePicker/ThemePicker.h
)
set_target_properties(ThemePicker PROPERTIES AUTOMOC ON AUTOUIC ON AUTORCC ON)
target_link_libraries(ThemePicker
    ahoicpp_externals
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    GeneralConfig
)
target_compile_features(ThemePicker PUBLIC cxx_std_23)
target_include_directories(ThemePicker PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include/ThemePicker
    ${CMAKE_CURRENT_SOURCE_DIR}/../GeneralConfig/include/GeneralConfig
)
