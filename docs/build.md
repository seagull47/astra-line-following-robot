# Reproducing V6A · 工程复现

## Evidence / 版本依据

The paired A/B videos followed the V6A/B builds and preceded the diagnostic builds and V7A. The operator reported occasional clean laps on A and poor results on B. Timestamps and labels support V6A as a candidate. No competition flash log ties a digest to the 85-second result.

历史记录中，V6A 在 09:52 构建，V6B 在 09:53 构建，A 录像文件时间约 10:08，诊断版 10:14 后，V7A 为 10:34。文件时间只作旁证。更早也有用时 85 秒的试验，不能按成绩反推版本。六份 C 和头文件按字节保留，脚本改用外部路径并校验输出，µVision 工程为归档时补建。

## Build from root / 从仓库根目录构建

Windows PowerShell 5.1, Keil C51 9.60.7.0, BL51 6.22.4.0, OH51 2.7.0.0. Install separately, including the vendor REG52.H. Use a short ASCII checkout path. Example only, replace the installation root.

```powershell
$env:KEIL_ROOT = 'C:/Keil_v5'
powershell.exe -NoProfile -File ./firmware/build.ps1 -KeilRoot $env:KEIL_ROOT
Get-FileHash ./firmware/Objects/A3_Circle_V6A.hex -Algorithm SHA256
```

Use an approved script execution policy. The script recreates the output HEX and log in Objects. C51 compiles main, nec, control in that order with OPTIMIZE(11,SIZE), DEBUG and OBJECTEXTEND. BL51 uses RAMSIZE(256). OH51 emits Intel HEX. A mismatch fails the script. Check tool versions before using a different binary.

**IDE** Open [ASTRA.uvproj](../firmware/ASTRA.uvproj), select ASTRA and Rebuild. Alternatively run the following in PowerShell using the same installation.

```powershell
Set-Location firmware
Start-Process -FilePath "$env:KEIL_ROOT/UV4/UV4.exe" -ArgumentList '-r ASTRA.uvproj -t ASTRA -o uv.log' -Wait -WindowStyle Hidden
Get-FileHash ./Objects/ASTRA.hex
```

µVision emitted OPTIMIZE(8,SIZE) followed by the explicit OPTIMIZE(11,SIZE) override. Keep the override. Rebuild when switching methods.

两种方式均实编通过，0 警告、0 错误。两份 HEX 与归档前原文件 SHA-256 一致。

```text
7B997FA9F6A1A1C1F4ECAFF75DD54921953124EA0DE7B1C9DCF0AB1994C96F3C
```

BL51 reported data=97.1, xdata=0, code=2063 and restricted budget 0800H / 0800H (100%). The evaluation quota is full. Do not strip interrupt vectors. Keep the exact linked image. No programmer, MCU timing measurement or fresh road run was involved.

## Host replay / 主机回归

From the repository root run **python tests/run.py zig cc** (tested with Python 3.11 and Zig 0.13.0), or **python tests/run.py cc** with a compatible C99 compiler. No Python packages required by the runner.

Eight programs passed. The runner generates firmware_host.c in a temporary folder for the two tests that call main.c functions. It substitutes byte variables for hardware registers, removes C51 interrupt annotations and renames the embedded entry point. It links the original control.c and nec.c with HOST_TEST. No timing, tire slip, battery or hardware-in-the-loop claims follow from these tests.

历史头文件 control.h 的 5 ms 注释和手动校准声明已经过时。以 main.c 的 service 和 config.h 的 CONTROL_PERIOD_MS 为准。保留原文便于比对。主机回放不能验证中断延时、供电或机械行为。烧录前参看[接线说明](../hardware/README.md)。
