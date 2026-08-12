cmake_minimum_required(VERSION 3.16)
project(seal_card_host_tests C)

add_executable(
    seal_card_tests
    test_seal.c
    ../main/seal_controller.c
    ../main/seal_domain.c
    ../main/seal_protocol.c)
target_include_directories(seal_card_tests PRIVATE ../main)
target_compile_features(seal_card_tests PRIVATE c_std_11)
target_compile_options(
    seal_card_tests
    PRIVATE -Wall -Wextra -Werror -Wpedantic)

enable_testing()
add_test(NAME seal_card_contract COMMAND seal_card_tests)
