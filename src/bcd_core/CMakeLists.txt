ctrlwork_add_module(bcd_core
        ALIAS BcdCore
        SOURCES
            bcd_core.cpp
        ASM_SOURCES
            asm/decimal_math.asm
        ASM_EXPORTS
            asm_decimal_add
            asm_decimal_sub
            asm_decimal_mul
            asm_decimal_divmod
        INCLUDE_DIR "${PROJECT_SOURCE_DIR}/include"
)
