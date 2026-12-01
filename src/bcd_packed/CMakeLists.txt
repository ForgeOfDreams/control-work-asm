ctrlwork_add_module(bcd_packed
        ALIAS BcdPacked
        SOURCES
            bcd_packed.cpp
        INCLUDE_DIR "${PROJECT_SOURCE_DIR}/include"
        PRIVATE_DEPS
            CtrlWork::BcdCore
)
