# SDD ledger — plan: docs/superpowers/plans/2026-12-06-full-audit-fixes-and-rpi4-can.md

Pre-flight:
- Task 1 -> Task 2/3: CAN matrix `0x100`..`0x102` / `0x200` and P1 bitmask `0x7F` match Spec Section 5 & 6.1.
- Task 2 -> Task 3: `S32K144CanBridge` (`telemetryPatched`, `statusChanged`, `ackAlerts`, `toggleConnection`) consumed by `App.qml`, `TelemetryStore.qml`, `AlertBanner.qml`.
- Task 4 (`front-end/`): self-contained TypeScript/CSS/tests, synced with `0x100`..`0x102` JSON fields and P1 thresholds.

Task 1: complete (tests: run_verification.ps1 -> 4/4 host PASS, ARM ELF text=15524 data=1068 bss=16072)
Task 2: complete (tests: ctest test_can_codec -> 1/1 PASS, CanClusterCodec + SocketCAN bridge + 4096B serial cap)
Task 3: complete (tests: cmake build hmi_automotive_qt + ctest -> 1/1 PASS, QRC packaged, RPi4 scaler/ACK/fonts/GPU tuned)
Task 4: complete (tests: npm test -> 5/5 PASS, npm run build -> 0 errors)
Task 5: complete (all 4 verification gates green across S32K144, Qt 6, and Web)

Final review (fresh pro subagent 9faad31b-ab7e-4ae6-b70e-c009a0ba9b60):
- Final: Ruling: Re-graded reviewer's Minor #5 (SocketCAN read error overwritten by disconnectInterface) to Important — on RPi 4 ENETDOWN/bus unplug a real user would see "Đã ngắt" instead of the actual SocketCAN error — cost if wrong: none (cleaner separation via closeSocketQuietly).
- Final: fixed Qt 6.6-only `font.features` breaking RPi OS Bookworm Qt 6.4.2 — `testNoQt66OnlyQmlPropertiesForRpiBookworm` RED->GREEN, suite 11/11
- Final: fixed Web Serial stale `this.port` blocking reconnect after mid-stream unplug — `Finding #2` test RED->GREEN, suite 6/6
- Final: fixed IEEE-754 `152 * 0.1 > 15.2` false P1 battery alert in `CanClusterCodec` — `testDecode0x100Powertrain` boundary assertion RED->GREEN, suite 11/11
- Final: fixed SocketCAN fatal read error overwritten by disconnect status — `testCanBridgeAbortWithErrorPreservesErrorStatus` RED->GREEN, suite 11/11
- Final: minor (deferred): `CMakeLists.txt` `Qt6 6.2` floor vs `QQmlApplicationEngine::objectCreationFailed` (`Qt 6.4+`, unaffected on target RPi OS Bookworm `Qt 6.4.2`)
- Final: minor (deferred): `S32K144SerialBridge::handleError` leaves `m_serial` open on `ResourceError` (legacy desktop UART requires two clicks on toggle)
- Final: minor (deferred): `StubFreeRTOS_GetNotifyCount` resets `s_last_notify_bits` on `eNoAction` notify in test stub
- Final: minor (deferred): `DriveTPMSZone.qml` inner preferred height sum (~615 px vs 592 px) slightly crowds the 336 px chassis item while keeping `P R N D` unclipped
