# Claude Code Guidelines for lelamp_display

本工作区是 **AI Working Companion 设备固件**(Agent B),目标硬件 Waveshare ESP32-S3-Touch-LCD-4B(4 寸触摸屏 + ESP32-S3 + 8MB PSRAM)。

---

## 必读文档(优先级从高到低)

**所有权威文档都在 `~/playground/lelamp_runtime/`,本工作区是固件实现**:

1. `~/playground/lelamp_runtime/dev-implementation-plan.md` — 总体计划与分工(权威 SSOT)
2. `~/playground/lelamp_runtime/dev-protocol.md` — Mac↔设备 USB CDC JSON 协议契约
3. `~/playground/lelamp_runtime/dev-ai-working-companion.md` — 产品定位与背景
4. 本目录 `dev-display-integration.md` — 设备侧已有的接入设计文档(可参考,但以上面的为准)
5. Waveshare demo 包:`ESP32-S3-Touch-LCD-4B-Demos/` — 厂家示例代码

---

## 工作边界

**Agent B 负责**(本工作区):
- 整个固件代码(`src/`)
- LVGL UI 设计与实现(5 个状态屏)
- 像素角色绘制(`assets-source/`,Aseprite 源文件)
- USB CDC server 实现
- 触摸 / IMU 事件捕获与上报
- 屏幕颜色/边框作为状态"光晕"(机械臂没有实体灯)
- 工程配置(`platformio.ini`)

**Agent B 不做**:
- Mac 端 Python 代码(归 Agent A,在 `~/playground/lelamp_runtime/`)
- 舵机控制(归 Agent A)
- Demo 时序逻辑(归 Agent A)
- 协议规范文档(参考 Agent A 维护的 `dev-protocol.md`)

---

## 关键设计约束

1. **机械臂没有灯** — 一切"光晕/颜色/状态指示"用屏幕表达(背景色、边框色、脉冲)
2. **不引入"mode"抽象** — 设备只有 state(sleep/idle/busy/attention/celebrate),不要分"face mode"和"companion mode"
3. **Idle 状态自治** — Mac 发完 `set_state idle` 后不再管,设备自己循环 7 个表情变体 + 背景色呼吸
4. **屏幕永远不黑**(除非主程序退出)— 即使 Mac 断连,设备自己渲染 idle,不要熄屏

---

## Step-by-Step 任务

按 `~/playground/lelamp_runtime/dev-implementation-plan.md` 第 4 节执行(Step 1 → Step 6)。每个 Step 完成后自查测试方法是否通过,通过后再进入下一 Step。

---

## 协议变更流程

如需在协议里加字段或命令:
1. **不要**直接改本工作区代码
2. 先在 `~/playground/lelamp_runtime/dev-protocol.md` 提议变更
3. 通知用户(让用户告知 Agent A)
4. 双方达成共识 + 文档更新后,再实现

不允许"代码先行,文档后补"。

---

## 与已有 lelamp-display 项目的关系

`~/playground/lelamp-display/`(连字符)是早期的固件尝试,本工作区(`lelamp_display/`,下划线)是正式实现。**不要从那个项目里直接拷贝代码**,但可以参考其设计思路(尤其 protocol 解析模式、面部渲染思路)。

如有疑问,问用户。
