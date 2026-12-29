# Connections · 硬件与上车检查

Early board inspection identified **STC89C52RC** and an 11.0592 MHz crystal. The firmware assumes **12T**. REG52.H supplies register definitions only. The board schematic labels the bridge L298, but the heat sink covers its marking. Two 18650 cells power the chassis. Cell topology, pin order on replacement modules, wheel polarity and sensor spacing require physical verification.

早期实拍核对记录支持上述主控和晶振。最初提到的 AT89S51/52 未作为实物型号。驱动型号依据原理图，未拆散热片。以下为 [main.c](../firmware/main.c) 的逻辑接线，不代表排线针脚顺序。

```text
             forward / 车头
   L P3.7      C P0.0      R P3.6
   bit 0       bit 1       bit 2
      left pair    |    right pair
           rear / 车尾
```

| Function / 功能 | MCU | Behavior / 作用 |
|---|---|---|
| Left / 左桥 | P1.2, P1.3, P1.6 | A, B, PWM enable |
| Right / 右桥 | P1.4, P1.5, P1.7 | A, B, PWM enable |
| Obstacle / 左右避障 | P3.4, P3.5 | bits 3, 4. Either stops motion |
| Remote / 红外 | P3.3 | INT1 falling edges, Timer1 intervals |
| Buzzer / 蜂鸣器 | P2.3 | Active low |

Each side shares a direction and PWM target. Both reversal flags are zero. Probe readings are XORed with the captured white baseline. In **physical L/C/R order** 110 means left + center, encoded as integer **3**. 101 means both outer probes, integer 5.

1. 架空驱动轮，核对模块供电和公共地，确认 12T。上电时三路探头面对白底，前方无遮挡。约 252 ms 后锁存白底基准。Power up over white with a clear path.
2. 先核对按键和轮向，再落车。NEC address 00, hex commands **18/52/08/5A** for forward/back/left/right, **1C** stop, **15/07** faster/slower, **16** auto. 对应遥控 2/8/4/6、5、音量加减、0。EQ 不调速。
3. 让中心探头对准单线再按 0。全白、两侧同时见黑或有障碍时拒绝启动。Start on a single centered line. Check stop and obstacle response before track trials.

未记录电池串并联、稳压支路和电机插座极性，不能仅依据此表重接电源。未随仓库分发厂商资料。
