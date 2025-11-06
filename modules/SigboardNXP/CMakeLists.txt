#
# AUTO GENERATED - MARKED REGIONS WILL BE KEPT
# template version 3
#

# module setup:
#   - ${MODULE_NAME}: module name
ev_setup_cpp_module()

# ev@bcc62523-e22b-41d7-ba2f-825b493a3c97:v1
# insert your custom targets and additional config variables here
# ev@bcc62523-e22b-41d7-ba2f-825b493a3c97:v1

add_subdirectory(sigboard_comms)

target_include_directories(${MODULE_NAME}
    PRIVATE
        "sigboard_comms"
)

target_link_libraries(${MODULE_NAME}
    PRIVATE
        Pal::Sigslot
        sigboard_comms
)

target_sources(${MODULE_NAME}
    PRIVATE
        "powermeter/powermeterImpl.cpp"
        "board_support/evse_board_supportImpl.cpp"
        "rcd/ac_rcdImpl.cpp"
)


# ev@c55432ab-152c-45a9-9d2e-7281d50c69c3:v1
# insert other things like install cmds etc here
# ev@c55432ab-152c-45a9-9d2e-7281d50c69c3:v1
