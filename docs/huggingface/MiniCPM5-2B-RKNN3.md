# MiniCPM5-2B for RK1820 with RKNN3 1.2.0

This directory contains a standalone W4A16 group32 conversion of
[OpenBMB MiniCPM5-2B](https://huggingface.co/openbmb/MiniCPM5-2B/tree/d51d4c66ed6602a87bb6db31e61f0517e04cac22)
using [Rockchip Model Zoo](https://github.com/airockchip/rknn3-model-zoo/tree/7f8c7d848448fa14cf16ba359ca98405c8bb94b5)
and Toolkit 1.2.0. Download all four model files from this directory.
Check them with `sha256sum -c SHA256SUMS`. Keep the older 1.1.0 files separate.
Use matching RKLLM3 Server 1.2.0 and proxy libraries on the RK3588 host.
The tested PCIe device reported eight nodes and 2.43 GiB allocatable memory.
This package has no RK1828 or RK3572 validation.

With a 1024-token context, REASONING=off and REASONING_FORMAT=deepseek,
two synthetic light requests returned the expected structured calls in
0.623 s (English) and 0.643 s (Chinese). A control question returned 4 in
0.285 s. These are individual HTTP round trips, excluding speech recognition
and synthesis. No real devices were connected. Keep automatic control disabled
until you validate your own intents and safeguards.

### Device selection limits

In a second test the packaged server correctly handled four explicit commands.
It guessed Kitchen Light for “请开灯” with two lights available, and sometimes
reported device states it could not observe. With a more restrictive prompt
it avoided that guess but completed only three of six explicit commands.
Require an independent device and action check. Ask for clarification when
several devices match. Do not rely on a system prompt alone for authorization.

## 中文说明

此目录提供针对 RK1820 单独转换的 MiniCPM5-2B W4A16 group32 模型，采用 Apache 2.0 许可。
请下载本目录下全部四个模型文件并校验 SHA256SUMS，配合 1.2.0 版服务及代理库使用。
请勿混用旧版文件。未在 RK1828 或 RK3572 上验证此模型。
中英文模拟开灯请求及算术对照题均通过，延迟为单次本机 HTTP 请求耗时，不含语音识别和合成。
未连接真实家居设备，请先验证实际意图和安全措施再开启自动控制。

在后续测试中，模型对“请开灯”擅自选择了厨房灯，还会描述未经查询的设备状态。
更严格的提示词避免了这次误调用，但六条明确指令只正确调用了三条。
请独立校验目标设备和动作，存在歧义时先追问，不能只靠提示词授权。
