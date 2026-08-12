# Adapted for the seal-card milestones from Waveshare's
# examples/esp-idf/02_lvgl_demo_v9/main/CMakeLists.txt at
# e86eff98e8b63d84285a5c8a5b39cca1adde7815 (Apache-2.0).
idf_component_register(
    SRCS
        "main.c"
        "seal_controller.c"
        "seal_domain.c"
        "seal_protocol.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES
        esp_event
        esp_netif
        esp_timer
        esp_websocket_client
        esp_wifi
        mbedtls)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)

# Keep the warning compatibility applied by the selected official example.
idf_component_get_property(LVGL_LIB lvgl__lvgl COMPONENT_LIB)
target_compile_options(
    ${LVGL_LIB}
    PRIVATE
        -DLV_LVGL_H_INCLUDE_SIMPLE
        -Wno-error=attributes
        -Wno-error=cpp)
