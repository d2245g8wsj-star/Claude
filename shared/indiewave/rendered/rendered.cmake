# A plugin's rendered panel: the shared drawing code, the typeface of its
# figures, and the plates in the plugin's resources/panel/, which come out as
# <Target>Panel.h with one name per picture (off_jpg, lit_jpg, ...).
set(INDIEWAVE_RENDERED_DIR ${CMAKE_CURRENT_LIST_DIR})

function(indiewave_rendered_panel target)
    file(GLOB plates CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/resources/panel/*.jpg)

    juce_add_binary_data(${target}Panel HEADER_NAME ${target}Panel.h NAMESPACE ${target}Panel SOURCES ${plates})
    juce_add_binary_data(${target}Figures HEADER_NAME IndieWaveFigures.h NAMESPACE IndieWaveFigures
        SOURCES ${INDIEWAVE_RENDERED_DIR}/figures.ttf)

    target_sources(${target} PRIVATE ${INDIEWAVE_RENDERED_DIR}/Panel.cpp)
    target_link_libraries(${target} PRIVATE ${target}Panel ${target}Figures)
endfunction()
