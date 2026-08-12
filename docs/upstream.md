# Official firmware foundation

## Selected revision

- Repository: <https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C>
- Default branch inspected: `main`
- Selected commit: `e86eff98e8b63d84285a5c8a5b39cca1adde7815`
- Commit date: 2026-08-10
- Baseline: `examples/esp-idf/02_lvgl_demo_v9`
- Inspection date: 2026-08-11

The selected README declares ESP-IDF `v5.5.5` and `v6.0.2` as supported. This
project selects **ESP-IDF 6.0.2** because the exact upstream revision builds its
ESP-IDF examples against that release.

The baseline component manifest declares:

- `waveshare/esp32_s3_touch_amoled_1_75c` with constraint `^3.0.0`;
- `lvgl/lvgl` at `9.5.0`.

At inspection time, the ESP Component Registry listed `3.0.0` as the sole and
latest release of the `...1_75c` component and declared ESP-IDF `>=5.5`.
Milestone one therefore pins the exact managed BSP version **3.0.0** and LVGL
version **9.5.0**. The implementation must use the managed component; it must
not vendor the complete upstream repository or a custom BSP.

Foundational simplicity rule: import only files needed by the current slice,
remove unused example/demo machinery, and prefer less adapted code over a
generalized foundation. Upstream availability never justifies speculative code.

## Authorized import map

No upstream source is present in the bootstrap commit. The first implementor is
authorized to copy or adapt only this minimal baseline at the selected commit:

| Official source path | Planned local path | Treatment |
| --- | --- | --- |
| `examples/esp-idf/02_lvgl_demo_v9/CMakeLists.txt` | `CMakeLists.txt` | Copy, then rename the project if useful. |
| `examples/esp-idf/02_lvgl_demo_v9/partitions.csv` | `partitions.csv` | Copy unchanged unless a documented build need requires the smallest adaptation. |
| `examples/esp-idf/02_lvgl_demo_v9/sdkconfig.defaults` | `sdkconfig.defaults` | Copy/adapt source defaults; never track generated `sdkconfig`. |
| `examples/esp-idf/02_lvgl_demo_v9/main/CMakeLists.txt` | `main/CMakeLists.txt` | Adapt to the seal-card sources and remove unused LVGL demos. |
| `examples/esp-idf/02_lvgl_demo_v9/main/component.mk` | `main/component.mk` | Copy only if retained by the minimal import. |
| `examples/esp-idf/02_lvgl_demo_v9/main/idf_component.yml` | `main/idf_component.yml` | Adapt to exact BSP `3.0.0` and LVGL `9.5.0`. |
| `examples/esp-idf/02_lvgl_demo_v9/main/main.c` | `main/main.c` | Adapt or replace with the bounded application entry point. |

The implementor must report the actual mapping and resolved lock versions in
`docs/handoffs/implementation-result.md`. The orchestrator will reconcile this
document after review.

## License and attribution

The selected upstream repository is Apache-2.0 licensed and contains no root
`NOTICE` file at the selected revision. When upstream files are copied or
adapted, the implementation must:

- include a copy of the Apache License 2.0 with the redistributed work;
- retain applicable copyright, patent, trademark, and attribution notices;
- mark modified upstream files prominently as modified;
- preserve this origin URL, exact commit, and path mapping; and
- retain and review the separate licenses/notices of managed dependencies.

Apache-2.0 does not grant permission to use Waveshare trademarks beyond
reasonable attribution. No license or attribution obligation arises from the
forbidden `myProject3` repository because none of its material may be copied.

## Later reference donors only

These official examples may be inspected in later, separately approved
milestones but are not application bases for milestone one:

- `examples/esp-idf/01_AXP2101` — power and battery;
- `examples/esp-idf/04_Immersive_block` — QMI8658 motion input;
- `examples/esp-idf/05_Spec_Analyzer` — ES7210 microphone input.

Brookesia, Xiaozhi, phone-style launchers, the full upstream tree, and
`myProject3` are explicitly excluded as application foundations.

## Milestone-two read-only power inspection

On 2026-08-12, the orchestrator inspected the following without importing or
adapting source:

- the selected upstream commit's
  `examples/esp-idf/01_AXP2101/main/main.cpp`,
  `port_axp2101.cpp`, `axp2101_registers.h`, `CMakeLists.txt`, and `Kconfig`;
- managed BSP 3.0.0 display declarations and implementation;
- resolved managed `espressif/esp_lcd_co5300` 2.1.0 implementation;
- resolved managed `espressif/esp_lvgl_adapter` 0.6.3 sleep documentation; and
- Waveshare's official board schematic linked from
  <https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75C>.

The AXP2101 donor configures board power outputs, charging, IRQs, polling, and
telemetry through raw PMU register operations. It is not approved for copying
or adaptation in milestone two. The schematic places the LCD on
shared `VCC3V3`; a PMU output change is therefore not a display-only control and
is outside the safe bounded slice.

Managed BSP 3.0.0 exposes `bsp_display_backlight_off()`, implemented as
brightness zero through CO5300 command `0x51`. The CO5300 driver also supports
panel `DISPOFF`, but the current high-level BSP start path retains its panel
handle internally. Replacing that path, capturing a private handle, patching or
vendoring the BSP, or adding adapter/MCU sleep would cost more mechanism and
risk than the one-call demo hypothesis. None is authorized by the milestone-two
contract.

No new copied/adapted path or attribution obligation results from this
inspection. Any future upstream import requires a separately approved map and
the Apache-2.0 handling above.

## Milestone-three transport and endpoint dependencies

The orchestrator inspected these official releases on 2026-08-12 without
adding or installing them:

- Espressif `esp-protocols`, component
  `espressif/esp_websocket_client` **1.8.0**, tag
  `websocket-v1.8.0`, commit
  `70bf122fc8bc74622dcf7e15233b5b2af9088df5`,
  <https://github.com/espressif/esp-protocols/tree/websocket-v1.8.0/components/esp_websocket_client>;
- Node.js major **24** (local inspection runtime 24.16.0),
  <https://nodejs.org/>; and
- `websockets/ws` **8.21.0**, tag `8.21.0`, commit
  `bca91adf15677e47dbe4f959653452727be28b94`,
  <https://github.com/websockets/ws/tree/8.21.0>.

The Espressif component manifest declares ESP-IDF `>=5.0`, so 1.8.0 supports
this project's ESP-IDF 6.0.2 selection. It is Apache-2.0 licensed and must be
consumed as an exact managed component; do not copy, vendor, or replace it with
custom WebSocket or TLS code. Preserve the dependency's license and notices in
any redistribution.

`ws` 8.21.0 declares Node.js `>=10` and is MIT licensed. M3 selects Node.js 24
and an exact package lock. Endpoint code may depend directly on `ws` only; do
not add a web framework, TLS framework, database, queue, ORM, cloud SDK, or
provider abstraction. If installed dependency material is redistributed, its
MIT copyright and permission notice must remain available.

No M3 upstream source path is approved for copying or adaptation. Firmware
links the managed component, while original endpoint code lives under `cloud/`.
Local endpoint tests may use loopback `ws://`; public device traffic must use
`wss://`, with deployment/TLS termination deferred to a separately approved
hosting decision.
