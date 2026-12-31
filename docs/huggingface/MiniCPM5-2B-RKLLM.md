---
license: apache-2.0
base_model: openbmb/MiniCPM5-2B
pipeline_tag: text-generation
language: [en, zh]
tags: [rkllm, rk3576, rk3588, w8a8]
---
# MiniCPM5-2B for RK3576 and RK3588

These W8A8 text models were converted from
[OpenBMB MiniCPM5-2B](https://huggingface.co/openbmb/MiniCPM5-2B/tree/d51d4c66ed6602a87bb6db31e61f0517e04cac22)
with RKLLM Toolkit 1.3.1. Use RKLLM Runtime 1.3.1 on the matching onboard NPU.
Download the .rkllm file and SHA256SUMS in RK3576/ or RK3588/ for your board.
Run `sha256sum -c SHA256SUMS` in that directory before loading the model.
See [RKLLM Docker](https://github.com/Hanzo-Huang/rkllm-docker) for the server.

Both boards passed a synthetic English and Chinese light service test. Individual local requests took 8.59 and 8.67 seconds on RK3576, 5.07 and 5.03 seconds on RK3588. With separate HassTurnOn and HassTurnOff tools, both failed the Chinese fan request and an arithmetic control. These observations are single runs.

For text experiments only. Do not use for unattended device control.
Testing used synthetic HTTP requests and did not operate any devices.

## 中文说明

本模型由 OpenBMB MiniCPM5-2B 经 RKLLM Toolkit 1.3.1 转换和 W8A8 量化得到。
请按芯片型号选择对应目录，下载模型和校验文件，验证 SHA256SUMS 后使用 RKLLM Runtime 1.3.1。
原始模型和转换版本均采用 Apache 2.0 许可。

两款开发板均通过了模拟的中英文开灯服务调用测试。分别提供开关工具时，中文关风扇指令和算术对照题均失败。以上延迟为单次测量。

仅供文本实验。测试使用模拟请求，未连接真实设备，请勿用于无人值守的家居控制。
