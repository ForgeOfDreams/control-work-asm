add_executable(ctrlwork_unit_tests test_control_work.cpp)
target_link_libraries(ctrlwork_unit_tests PRIVATE
        CtrlWork::BigInt
        CtrlWork::BcdPacked
        CtrlWork::BcdUnpacked
        CtrlWork::Matrix
        CtrlWork::Text
        CtrlWork::Graphics
)
ctrlwork_configure_target(ctrlwork_unit_tests)
add_test(NAME ctrlwork.unit COMMAND ctrlwork_unit_tests)
set_tests_properties(ctrlwork.unit PROPERTIES LABELS "unit")
