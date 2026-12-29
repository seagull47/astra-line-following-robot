# Track log · 实测与复盘

Times are seconds. One run per early variant. No normalization for battery charge, operator intervention or penalties. The competition run is separate. 数据来自组内计时标注、视频估算和赛后反馈。各组计时条件不完全一致，不用于推导稳定率。

| Stage / 阶段 | Change / 改动 | s | Evidence |
|---|---|---:|---|
| Early A | Earlier A/B comparison | 77.2 | Video 0.7–77.9 |
| Early B | Earlier A/B comparison | 82.3 | Video 0.9–83.2 |
| A1 | Straight target 14 / 直道提速 | 76 | Run label |
| A2 | Center wait 100 ms / 缩短等待 | 74 | Run label |
| A3 | Base 12 / 基础档位提高 | 73 | Run label |
| A4 | Mild turn divisor 2 / 提高内侧轮输出 | 93 | Run label |
| Competition | Team result / 正式成绩 | 85 | Zero penalty, firmware unconfirmed |

Early B was 5.1 s slower. Estimated first loop and final bends added 1.0 and 1.3 s respectively. The remaining difference is unexplained. A3 led A2 by only one second. No repeated trials establish superiority. These early labels predate V6A/B.

## Failures and responses / 故障与处理

- **V4** 汇入口冲出、普通弯后退串线。A wide signal can describe more than one place. Reverse travel can reach another lane. These are plausible mechanisms without synchronized telemetry.
- **V5B** [Loop footage](../assets/ring.mp4), 40.0–46.3 s of a practice run. 从识别到入环再到出环，采用分阶段控制。This clip shows a successful segment only.
- **V6A** [Turn footage](../assets/turn.mp4), 5.45–7.90 s of the paired A recording. Marker detection waits 512 active updates. After three filtered 101 readings, the crossing hold and near-fork skip reject early turns. A left probe can then trigger 55 updates of entry bias. Two 256-update blocks suppress merging, followed by a 256-update merge window. Both outer probes trigger 45 updates of alignment and 100 of left-branch suppression. The loop depends on speed and track geometry.
- **Recovery** 短时丢线保留转向，持续 500 ms 后先停约 20 ms。倒车中有效单线型持续三次后停车约 52 ms 再检。累计倒车请求不超过约 520 ms。宽线持续约 300 ms 也会停车。停车原因没有同步遥测，缺电猜测未证实。
- **V6B / V7A** B increased the right pivot cap from 7 to 9. Driver feedback was poor. V7A reduced ordinary mild-turn targets under selected states, typically 12/4 to 11/3. No matching V7A lap has been confirmed. Neither variant replaces the baseline.

## Regression map / 回归覆盖

| Test | Scope |
|---|---|
| test_launch | Start guard, marker rearming, obstacles |
| test_circle | Marker rejection and full state sequence |
| test_entry | Entry under wide patches and stop overrides |
| test_merge | Merge boundaries and duplicate-entry suppression |
| test_steering | Straight, gap and delayed turn boost |
| test_hairpin | Direction, pivot caps and speed keys |
| test_backoff | Loss, pause, reverse limit and reacquisition |
| test_ir_frames | 256 NEC command values, repeats and invalid timing |

Next field trial / 后续复测建议：固定起点和计时线，记录电池状态、烧录 HEX 哈希、入环与出环、是否人工干预、出线位置、罚时和完赛时间。交替运行各版本，保留失败样本，再比较无罚完赛率和用时中位数。此为计划，尚无重复统计。
