ctrlwork_add_module(graphics
        ALIAS Graphics
        SOURCES
            graphics.cpp
        ASM_SOURCES
            asm/graphics.asm
        ASM_EXPORTS
            asm_graphics_draw_line
            asm_graphics_draw_ellipse
        INCLUDE_DIR "${PROJECT_SOURCE_DIR}/include"
)
