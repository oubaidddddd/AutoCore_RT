# AutoCore RT

AUTOSAR Classic-inspired ECU runtime platform, with a FreeRTOS real-time
core, a Linux CAN gateway, and (later phases) UDS diagnostics and a Qt
supervision dashboard — see `AutoCore_RT_Cahier_des_charges.docx` for the
full specification.

The project is split into independently buildable/testable sub-projects,
each in its own folder (and originally developed on its own branch,
merged into `main` once validated):

| Sub-project | Folder | Status |
|---|---|---|
| P1 — FreeRTOS ECU Core | [`freertos-ecu-core/`](freertos-ecu-core/) | Done (POSIX + QEMU `mps2-an385` ports) |
| P2 — CAN driver & bus | [`can-driver/`](can-driver/) | Done (real SocketCAN on `vcan0`, end-to-end tested) |
| P3 — RTE & Linux gateway | — | Not started |
| P4 — UDS diagnostics | — | Not started |
| P5 — Qt dashboard | — | Not started |
| P6 — Yocto integration | — | Not started |
| P7 — CI/CD | — | Not started |

Each sub-project folder has its own README with build/run/test
instructions.
