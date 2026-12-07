# Fuzz harnesses for iceoryx, built against the sanitized iceoryx install tree that mayhem/build.sh
# produces (find_package resolves the include dirs and the static-lib link order).
cmake_minimum_required(VERSION 3.16)
project(iceoryx_mayhem_harnesses C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(cpptoml REQUIRED)
find_package(iceoryx_platform REQUIRED)
find_package(iceoryx_hoofs REQUIRED)
find_package(iceoryx_posh REQUIRED)

set(LIB_FUZZING_ENGINE "-fsanitize=fuzzer" CACHE STRING "libFuzzer link flag")
set(STANDALONE_FUZZ_MAIN "" CACHE FILEPATH "run-once driver (C source)")
set(LSAN_OFF "${CMAKE_CURRENT_SOURCE_DIR}/../lsan_off.cc" CACHE FILEPATH "__lsan_is_turned_off() hook")

add_library(standalone_main OBJECT ${STANDALONE_FUZZ_MAIN})
set_source_files_properties(${STANDALONE_FUZZ_MAIN} PROPERTIES LANGUAGE C)

set(LIBS iceoryx_posh::iceoryx_posh_config iceoryx_posh::iceoryx_posh_gateway
         iceoryx_posh::iceoryx_posh_roudi iceoryx_posh::iceoryx_posh iceoryx_hoofs::iceoryx_hoofs)

foreach(h fuzz_roudi_config_toml fuzz_gateway_config_toml fuzz_ipc_message fuzz_serialization
          fuzz_string fuzz_cli_parser fuzz_roudi_cmdline)
    add_executable(${h} ${h}.cpp ${LSAN_OFF})
    target_link_libraries(${h} PRIVATE ${LIBS})
    target_link_options(${h} PRIVATE ${LIB_FUZZING_ENGINE})
    add_executable(${h}-standalone ${h}.cpp ${LSAN_OFF} $<TARGET_OBJECTS:standalone_main>)
    target_link_libraries(${h}-standalone PRIVATE ${LIBS})
endforeach()
