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
