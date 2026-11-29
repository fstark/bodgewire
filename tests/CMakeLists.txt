include(FetchContent)
FetchContent_Declare(Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.7.1
)
FetchContent_MakeAvailable(Catch2)

add_executable(bw_tests
  asm/asm6502_test.cpp
  asm/asmz80_test.cpp
  asm/mos6502_disassembler_test.cpp
  asm/z80_opcodes.cpp
  board/board_check_test.cpp
  board/boards_test.cpp
  board/copper_test.cpp
  board/footprint_test.cpp
  board/geometry_test.cpp
  board/kicad_board_test.cpp
  board/kicad_netlist_test.cpp
  board/kicad_pcb_writer_test.cpp
  board/place_rules_test.cpp
  board/placer_test.cpp
  board/sexpr_test.cpp
  devices/bmp_test.cpp
  devices/led_glow_test.cpp
  devices/tv_input_test.cpp
  devices/tv_test.cpp
  instruments/logic_analyzer_test.cpp
  instruments/logic_probe_test.cpp
  instruments/multimeter_test.cpp
  instruments/oscilloscope_test.cpp
  machine/crack_test.cpp
  machine/electrical_test.cpp
  machine/fault_draw_test.cpp
  machine/input_edges_test.cpp
  machine/knob_setting_test.cpp
  machine/machine_list_test.cpp
  machine/machine_test.cpp
  machine/test_points.cpp
  machine/typing_test.cpp
  machine/vetting_script_test.cpp
  machine/press_test.cpp
  machine/progress_test.cpp
  machine/puzzle_test.cpp
  machine/repair_test.cpp
  manual/manual_test.cpp
  manual/markdown_test.cpp
  machines/board_probe_test.cpp
  machines/board_repair_test.cpp
  machines/repair_validation_test.cpp
  machines/bus_load_test.cpp
  machines/bw80_puzzles_test.cpp
  machines/bw80_rig.cpp
  machines/bw80_screen.cpp
  machines/bw80_test.cpp
  machines/bw1_model.cpp
  machines/bw1_rig.cpp
  machines/bw1_test.cpp
  machines/bw1_puzzles_test.cpp
  machines/bw1_model_test.cpp
  machines/bw1_monitor_test.cpp
  machines/bw1_selftest_test.cpp
  machines/bw2001_firmware_test.cpp
  machines/bw2001_harness.cpp
  machines/bw2001_model.cpp
  machines/bw2001_model_test.cpp
  machines/bw2001_puzzles_test.cpp
  machines/bw2001_rig.cpp
  machines/bodge_wire_test.cpp
  machines/ball_test.cpp
  machines/bw2001_screen.cpp
  machines/bw2001_test.cpp
  machines/chaser_test.cpp
  machines/counter_test.cpp
  machines/dice_test.cpp
  machines/heartbeat_test.cpp
  machines/led_computer_test.cpp
  machines/knob_test.cpp
  machines/logic_analyzer_test.cpp
  machines/manuals_test.cpp
  machines/message_test.cpp
  machines/typewriter_test.cpp
  machines/net_drivers_test.cpp
  machines/scope_meter_test.cpp
  machines/pin_faults_test.cpp
  machines/shorts_power_test.cpp
  machines/stopwatch_test.cpp
  machines/tennis_test.cpp
  machines/test_pattern_faults_test.cpp
  machines/test_pattern_test.cpp
  machines/tv_page.cpp
  machines/tv_window.cpp
  netlist/builder_test.cpp
  netlist/bw1_bench_test.cpp
  netlist/bw2001_bench_test.cpp
  netlist/bw2001_netlist_test.cpp
  netlist/bw80_bench_test.cpp
  netlist/diagnostic_test.cpp
  netlist/pet_roms_test.cpp
  netlist/net_pins_test.cpp
  netlist/parser_test.cpp
  netlist/ram_bench_test.cpp
  netlist/rom_directory_test.cpp
  netlist/sample_test.cpp
  netlist/switch_bench_test.cpp
  netlist/units_test.cpp
  parts/capacitor_test.cpp
  parts/catalogue_test.cpp
  parts/connector_test.cpp
  parts/digit_test.cpp
  parts/gate_package_test.cpp
  parts/keyboard_test.cpp
  parts/led_test.cpp
  parts/ls107_test.cpp
  parts/ls138_test.cpp
  parts/ls139_test.cpp
  parts/matrix_keyboard_test.cpp
  parts/membrane_keyboard_test.cpp
  parts/press_queue_test.cpp
  parts/mc3446_test.cpp
  parts/ls154_test.cpp
  parts/ls157_test.cpp
  parts/ls161_test.cpp
  parts/ls164_test.cpp
  parts/ls165_test.cpp
  parts/ls175_test.cpp
  parts/ls244_test.cpp
  parts/ls273_test.cpp
  parts/ls365_test.cpp
  parts/ls373_test.cpp
  parts/ls47_test.cpp
  parts/ls48_test.cpp
  parts/ls74_test.cpp
  parts/ls90_test.cpp
  parts/zx80_keys_test.cpp
  parts/ls93_test.cpp
  parts/memory_block_test.cpp
  parts/mos6502_cases.cpp
  parts/mos6502_conformance_test.cpp
  parts/mos6502_core_test.cpp
  parts/mos6502_test.cpp
  parts/mos6520_test.cpp
  parts/mos6522_core_test.cpp
  parts/mos6522_test.cpp
  parts/mos6530_test.cpp
  parts/oscillator_test.cpp
  parts/paddle_test.cpp
  parts/power_on_reset_test.cpp
  parts/ram2114_test.cpp
  parts/ram6102_test.cpp
  parts/resistor_network_test.cpp
  parts/rom_contents_test.cpp
  parts/rom_test.cpp
  parts/shift_register_2518_test.cpp
  parts/shift_register_2524_test.cpp
  parts/switch_test.cpp
  parts/ttl100_test.cpp
  parts/ttl125_test.cpp
  parts/ttl145_test.cpp
  parts/ttl177_test.cpp
  parts/z80_cases.cpp
  parts/z80_conformance_test.cpp
  parts/z80_core_test.cpp
  parts/z80_stub_test.cpp
  parts/z80_test.cpp
  runner/analyzer_consumer_test.cpp
  runner/channel_nets_test.cpp
  runner/dispatcher_test.cpp
  runner/led_consumer_test.cpp
  runner/led_input_test.cpp
  runner/meter_consumer_test.cpp
  runner/probe_consumer_test.cpp
  runner/runner_test.cpp
  runner/scope_consumer_test.cpp
  runner/spsc_ring_test.cpp
  runner/triple_buffer_test.cpp
  runner/tv_consumer_test.cpp
  session/procedural_puzzle_test.cpp
  session/puzzle_maker_test.cpp
  session/session_test.cpp
  session/vetting_test.cpp
  sim/check_test.cpp
  sim/circuit_test.cpp
  sim/event_queue_test.cpp
  sim/joined_test.cpp
  sim/logic_test.cpp
  sim/fixtures_test.cpp
  sim/quiet_test.cpp
  sim/recorder_test.cpp
  sim/rng_test.cpp
  sim/simulator_test.cpp
  sim/switched_test.cpp
  sim/time_test.cpp
  sim/vcd_test.cpp
  text/text_test.cpp
  view/bench_options_test.cpp
  view/bench_places_test.cpp
  view/binder_test.cpp
  view/board_marks_test.cpp
  view/contents_defaults_test.cpp
  view/board_scene_test.cpp
  view/chip_body_test.cpp
  view/digit_shape_test.cpp
  view/fingers_test.cpp
  view/flip_corner_test.cpp
  view/focus_test.cpp
  view/keyboard_layout_test.cpp
  view/launcher_lanes_test.cpp
  view/machine_slot_test.cpp
  view/meter_reading_test.cpp
  view/neon_sign_test.cpp
  view/memory_contents_test.cpp
  view/output_frame_test.cpp
  view/pace_test.cpp
  view/reading_size_test.cpp
  view/settings_test.cpp
  view/matrix_keyboard_layout_test.cpp
  view/number_pad_test.cpp
  view/pencil_marks_test.cpp
  view/pin_marks_test.cpp
  view/power_cycle_test.cpp
  view/repair_ack_test.cpp
  view/analyzer_layout_test.cpp
  view/scope_layout_test.cpp
  view/scope_reading_test.cpp
  view/shelf_layout_test.cpp
  view/time_text_test.cpp
  view/time_view_test.cpp
  view/tv_controls_test.cpp
  view/viewport_test.cpp
)
target_link_libraries(bw_tests PRIVATE bw_asm bw_board bw_devices bw_instruments bw_machine bw_manual
                                       bw_runner bw_session bw_sim_fixtures bw_view bw_warnings
                                       Catch2::Catch2WithMain)
target_compile_definitions(bw_tests PRIVATE BW_FOOTPRINT_DIR="${PROJECT_SOURCE_DIR}/footprints"
                                           BW_ROOT_DIR="${PROJECT_SOURCE_DIR}"
                                           BW_6502_DATA_DIR="${PROJECT_SOURCE_DIR}/tests/data/6502"
                                           BW_6502_EXTERNAL_DIR="${PROJECT_SOURCE_DIR}/external/6502"
                                           BW_Z80_DATA_DIR="${PROJECT_SOURCE_DIR}/tests/data/z80"
                                           BW_Z80_EXTERNAL_DIR="${PROJECT_SOURCE_DIR}/external/z80")

include(Catch)
catch_discover_tests(bw_tests)

# The BW-2001 conformance set, one ctest a session so they run in parallel (a hidden Catch case,
# one section a session: tests/netlist/bw2001_netlist_test.cpp). Skipped in debug (exit 4).
file(GLOB sessions CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/tests/data/basic/*.txt)
foreach(session ${sessions})
  get_filename_component(name ${session} NAME_WE)
  add_test(NAME "bw2001 conformance: ${name}"
           COMMAND bw_tests "bw2001 netlist conformance (release)" -c "${name}.txt")
  set_tests_properties("bw2001 conformance: ${name}" PROPERTIES SKIP_RETURN_CODE 4)
endforeach()

# bw asm on every ROM program: its output must be the committed .rom beside it.
file(GLOB programs CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/machines/*/roms/*.asm
     ${PROJECT_SOURCE_DIR}/machines/*/debug-roms/src/*.asm
     ${PROJECT_SOURCE_DIR}/bench/*.asm)
foreach(program ${programs})
  get_filename_component(name ${program} NAME_WE)
  get_filename_component(dir ${program} DIRECTORY)
  add_test(NAME asm_${name}
           COMMAND ${CMAKE_COMMAND} -DBW=$<TARGET_FILE:bw> -DSOURCE=${program}
                   -DEXPECTED=${dir}/${name}.rom
                   -DOUT=${CMAKE_CURRENT_BINARY_DIR}/asm_${name}.rom
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/asm_cli.cmake)
endforeach()

# A Procedural Puzzle made on each Machine with a Vetting Script (P8d), one ctest a Machine so
# they run in parallel (a hidden Catch case, one section a Machine:
# tests/session/procedural_puzzle_test.cpp). The slow Machines skip themselves in debug (exit 4).
file(GLOB scripts CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/machines/*/puzzles/random.bwr)
foreach(script ${scripts})
  get_filename_component(puzzles ${script} DIRECTORY)
  get_filename_component(dir ${puzzles} DIRECTORY)
  get_filename_component(name ${dir} NAME)
  add_test(NAME "procedural puzzle: ${name}"
           COMMAND bw_tests "procedural puzzle: a Machine" -c "${name}")
  set_tests_properties("procedural puzzle: ${name}" PROPERTIES SKIP_RETURN_CODE 4)
endforeach()

# bw random: the same Fault for the same seed, a line bw run loads as a Puzzle.
add_test(NAME bw_random
         COMMAND ${CMAKE_COMMAND} -DBW=$<TARGET_FILE:bw> -DMACHINES=${PROJECT_SOURCE_DIR}/machines
                 -DOUT=${CMAKE_CURRENT_BINARY_DIR}/bw_random
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/bw_random.cmake)

# bw run --leds: its lines on an LED and on digits, its refusal without lamps.
add_test(NAME run_leds
         COMMAND ${CMAKE_COMMAND} -DBW=$<TARGET_FILE:bw> -DMACHINES=${PROJECT_SOURCE_DIR}/machines
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/run_leds.cmake)

# The Tiny BASIC conformance sessions on the reference interpreter (P5o).
find_package(Python3 3.9 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
  file(GLOB sessions CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/tests/data/basic/*.txt)
  set(tiny_basic ${CMAKE_CURRENT_SOURCE_DIR}/basic/tiny_basic.py)
  add_test(NAME basic_conformance
           COMMAND ${Python3_EXECUTABLE} -I ${tiny_basic} check ${sessions})
  add_test(NAME basic_mutation
           COMMAND ${Python3_EXECUTABLE} -I ${tiny_basic} check --mutate ${sessions})
endif()

# KiCad's own design rule check on every committed Board; no kicad-cli, no tests.
find_program(BW_KICAD_CLI kicad-cli PATHS /Applications/KiCad/KiCad.app/Contents/MacOS)
if(BW_KICAD_CLI)
  file(GLOB boards CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/machines/*/board/*.kicad_pcb)
  foreach(board ${boards})
    get_filename_component(name ${board} NAME_WE)
    add_test(NAME drc_${name}
             COMMAND ${BW_KICAD_CLI} pcb drc --severity-error --exit-code-violations
                     -o ${CMAKE_CURRENT_BINARY_DIR}/${name}_drc.rpt ${board})
  endforeach()
  # A generated, unrouted Board: no DRC violation, only unconnected pads.
  file(GLOB rules CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/machines/*/board/*.place)
  foreach(rule ${rules})
    get_filename_component(name ${rule} NAME_WE)
    get_filename_component(board_dir ${rule} DIRECTORY)
    file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/place_${name})
    add_test(NAME place_drc_${name}
             COMMAND ${CMAKE_COMMAND} -DBW=$<TARGET_FILE:bw> -DKICAD_CLI=${BW_KICAD_CLI}
                     -DNETLIST=${board_dir}/../${name}.bwn -DRULES=${rule}
                     -DOUT=${CMAKE_CURRENT_BINARY_DIR}/place_${name}/${name}.kicad_pcb
                     -P ${CMAKE_CURRENT_SOURCE_DIR}/place_drc.cmake)
  endforeach()
endif()
