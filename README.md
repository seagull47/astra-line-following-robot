# ASTRA · Four-wheel line-following robot

[中文](README.zh-CN.md) · [Wiring](hardware/README.md) · [Reproduction](docs/build.md) · [Run log](tests/results.md)

A four-wheel robot built around the STC89C52RC. Three binary probes must distinguish an ordinary turn from a tangent loop. A missed loop adds **20 seconds**. Our team finished the competition in **1:25 with no penalty**. The available records do not identify the race binary.

[![ASTRA following the black track](assets/track.jpg)](assets/turn.mp4)

**Watch** [A-series turn](assets/turn.mp4) · [V5B loop entry, lap and exit](assets/ring.mp4). Silent practice footage at real speed. These clips show different development stages.

## Inside the controller

```mermaid
flowchart LR
    Track[Track position] --> IR[Three probes]
    IR --> Filter[Majority vote and baseline]
    Filter --> State[Line / ring / recovery]
    State --> Bridge[Two PWM channels]
    Bridge --> Wheels[Left and right wheel pairs]
    Wheels --> Track
    Remote[NEC receiver] --> State
    Obstacle[Obstacle inputs] --> Stop[Stop override]
    Stop --> Bridge
```

- [main.c](firmware/main.c) separates timer-driven 20-step PWM from a nominal 4 ms control update. Each sensor uses a three-sample majority vote. The vehicle measures line position, with no encoder speed feedback.
- [control.c](firmware/control.c) requests 12/12 on center and 13/13 after 200 ms. Left + center requests 4/12. Left alone can reverse the inner pair at 7/20 for up to 120 ms including bridge dead time. Right turns mirror these requests.
- **Loop selection** starts after a 512-update launch guard. Three filtered outer-only samples arm a left fork. The controller skips the near branch, turns at the far one and follows the line. A delayed merge window and temporary left-branch suppression prevent immediate re-entry.
- **Recovery** uses steering history during short gaps. After 500 ms of loss, reverse requests are limited to 520 ms total with a stationary recheck. A nearby lane can still fool three probes.

## What the runs changed

A1–A4 took 76, 74, 73 and 93 seconds in one trial each. We kept A3 as the tuning basis. V4 exposed two failures, overshooting the merge and backing onto a neighboring lane. [The experiments](tests/results.md) explain the separate mitigations and remaining uncertainty.

## Reproduce

On Windows with Keil C51 and Python 3.9+ installed, run from the repository root. Set KEIL_ROOT to the installation directory containing C51. Host tests also require a C compiler.

```powershell
powershell.exe -NoProfile -File ./firmware/build.ps1
python tests/run.py zig cc
```

The script checks the HEX against the archived **V6A** baseline. The last paired road tests support this choice, while the newer V7A lacks a matched road result. See [tool versions and evidence limits](docs/build.md).

## My role and team

I compared road runs, recorded variant timings, identified missed loops and off-track events, and used those observations to prioritize tuning. The project team combined hardware integration, firmware and track testing. The competition result belongs to the team. This archive does not assign individual ownership of the electronics or entire firmware.
