find_program(GLSL NAMES "glslang" REQUIRED)

set(SHADERS_SRC
    "shader.vert"
    "shader.frag"
)
set(SHADERS_COMPILED "")

foreach(SHADER ${SHADERS_SRC})
    set(SHADER_COMPILED "${CMAKE_CURRENT_BINARY_DIR}/${SHADER}.spv")

    add_custom_command(
        OUTPUT ${SHADER_COMPILED}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMAND ${GLSL}
        ARGS -V ${SHADER} -o ${SHADER_COMPILED}
        VERBATIM
        DEPENDS ${SHADER}
    )

    list(APPEND SHADERS_COMPILED ${SHADER_COMPILED})
endforeach()

add_custom_target(shaders DEPENDS ${SHADERS_COMPILED})
