---
license: apache-2.0
base_model: openbmb/MiniCPM5-1B
pipeline_tag: text-generation
language: [en, zh]
tags: [rknn3, rk3572, rk1820, w4a16]
---
# MiniCPM5-1B for RK3572 and RK1820

Experimental W4A16 group32 text generation. These are separate conversions of
[OpenBMB MiniCPM5-1B](https://huggingface.co/openbmb/MiniCPM5-1B/tree/ac83f813ba7da263c51a9f3ec37c2072597e54af)
using RKNN3 Toolkit 1.2.0 and [Rockchip Model Zoo](https://github.com/airockchip/rknn3-model-zoo/tree/7f8c7d848448fa14cf16ba359ca98405c8bb94b5).
The RK1820 exporter automatically selected W6A16 for the language head.
Use RKLLM3 Server 1.2.0 and matching runtime libraries. Each directory contains
the graph, weights, tokenizer, embedding table and SHA256SUMS. Verify all files
in the selected directory with `sha256sum -c SHA256SUMS`.

| Directory | Hardware | Test result |
| --- | --- | --- |
| RK3572/w4a16 | 4 GiB RK3572, native driver 1.1.3 | Passed basic text inference |
| RK1820/w4a16 | PCIe accelerator on RK3588, 8 nodes, about 2.43 GiB allocatable | Passed basic text inference |

Both targets returned Paris, 8 for 3 + 5, 北京 for the capital of China and 你好
for hello. With a 1024-token runtime context, the last three local HTTP calls
took 0.72/0.24/0.29 seconds on RK3572 and 0.31/0.07/0.05 seconds on RK1820.
These are individual short responses and include startup effects. Results
depend on prompt, sampling and software versions. The 1.1 RK3572 graph and
runtime failed during decode and are excluded.

**Do not use for unattended device control.** Synthetic Home Assistant probes
returned incorrect service arguments and occasional tool calls on unrelated
questions. These artifacts are released for text experiments only.
See [RKLLM3 Docker](https://github.com/Hanzo-Huang/rkllm3-docker) for deployment.

## 中文说明

此处提供分别为 RK3572 和 RK1820 转换的 W4A16 文本模型。请下载对应目录的全部文件，
校验 SHA256SUMS，并使用匹配的 RKNN3 和 RKLLM3 Server 1.2.0。
两台设备均通过了简单的中英文问答、翻译和算术测试。RK3572 的旧版 1.1 组合在解码时出错。
智能家居工具调用仍会生成错误参数，也可能在普通问答中误调用工具，不能用于无人值守的设备控制。
RK1820 转换器自动将语言模型输出层设为 W6A16。
原始模型由 OpenBMB 发布，量化转换保留 Apache 2.0 许可。
