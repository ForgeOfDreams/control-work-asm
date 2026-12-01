ctrlwork_add_module(text
        ALIAS Text
        SOURCES
            text.cpp
        ASM_SOURCES
            asm/text.asm
        ASM_EXPORTS
            asm_text_xor
            asm_text_collapse_spaces
            asm_text_align_line
            asm_text_statistics
        INCLUDE_DIR "${PROJECT_SOURCE_DIR}/include"
)
