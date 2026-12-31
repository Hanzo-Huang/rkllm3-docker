---
license: apache-2.0
base_model: openbmb/MiniCPM5-1B
pipeline_tag: text-generation
language: [en, zh]
tags: [rkllm, rk3576, rk3588, w8a8]
---
# MiniCPM5-1B for RK3576 and RK3588

These W8A8 text models were converted from
[OpenBMB MiniCPM5-1B](https://huggingface.co/openbmb/MiniCPM5-1B/tree/ac83f813ba7da263c51a9f3ec37c2072597e54af)
with RKLLM Toolkit 1.3.1. Use RKLLM Runtime 1.3.1 on the matching onboard NPU.
Download the .rkllm file and SHA256SUMS in RK3576/ or RK3588/ for your board.
Run `sha256sum -c SHA256SUMS` in that directory before loading the model.
See [RKLLM Docker](https://github.com/Hanzo-Huang/rkllm-docker) for the server.

Both boards passed basic bilingual text checks. The generic Home Assistant service tests failed. The RK3576 W4A16 G128 trial was inaccurate and is excluded.

For text experiments only. Do not use for unattended device control.
Testing used synthetic HTTP requests and did not operate any devices.

## 中文说明

本模型由 OpenBMB MiniCPM5-1B 经 RKLLM Toolkit 1.3.1 转换和 W8A8 量化得到。
请按芯片型号选择对应目录，下载模型和校验文件，验证 SHA256SUMS 后使用 RKLLM Runtime 1.3.1。
原始模型和转换版本均采用 Apache 2.0 许可。

两款开发板均通过基础中英文问答，但未通过智能家居服务调用测试。RK3576 的 W4A16 G128 版本回答有误，已排除。

仅供文本实验。测试使用模拟请求，未连接真实设备，请勿用于无人值守的家居控制。
