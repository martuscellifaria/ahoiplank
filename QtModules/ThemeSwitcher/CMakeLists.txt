find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick)

add_library(ThemeSwitcher STATIC
    src/ThemeSwitcher.cpp
    include/ThemeSwitcher/ThemeSwitcher.h
)
set_target_properties(ThemeSwitcher PROPERTIES AUTOMOC ON AUTOUIC ON AUTORCC ON)
target_link_libraries(ThemeSwitcher
    ahoicpp_externals
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    GeneralConfig
)
target_compile_features(ThemeSwitcher PUBLIC cxx_std_23)
target_include_directories(ThemeSwitcher PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include/ThemeSwitcher
    ${CMAKE_CURRENT_SOURCE_DIR}/../GeneralConfig/include/GeneralConfig
)
