ctrlwork_add_module(bcd_unpacked
        ALIAS BcdUnpacked
        SOURCES
            bcd_unpacked.cpp
        INCLUDE_DIR "${PROJECT_SOURCE_DIR}/include"
        PRIVATE_DEPS
            CtrlWork::BcdCore
)
