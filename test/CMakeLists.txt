add_executable(rlgui_smoke_test
	c/smoke_test.c
)

target_link_libraries(rlgui_smoke_test PRIVATE rlgui::rlgui)

add_test(NAME rlgui_smoke_test COMMAND rlgui_smoke_test)
