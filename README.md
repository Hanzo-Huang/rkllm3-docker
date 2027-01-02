# RKLLM3 Docker

Run pre-converted RKNN3 LLM models on RK3572 boards and RK1820/RK1828 PCIe accelerators through Rockchip's OpenAI-compatible HTTP API. RK3572 uses the native NPU runtime; RK182x uses the host transfer proxy.

[![Build environment image](https://github.com/Hanzo-Huang/rkllm3-docker/actions/workflows/build-env-image.yml/badge.svg)](https://github.com/Hanzo-Huang/rkllm3-docker/actions/workflows/build-env-image.yml)
![Platform](https://img.shields.io/badge/platform-Linux%20ARM64-blue)
![Project status](https://img.shields.io/badge/status-personal%20testing-orange)

The ARM64 images bundle model files. Version 1.1.0 images include the server and runtime. Version 1.2.0 uses automatic setup on RK3572 and host runtime mounts on RK1820. Choose the image for your chip and installed runtime in the [model table](#configured-model-images).

> [!IMPORTANT]
> This repository **runs and packages pre-converted RKNN3 models**. Model conversion is performed with Rockchip's RKNN3 toolchain before using this project.

> [!WARNING]
> **Personal testing project:** This is not a stable release or a complete RKNN3 platform. Bugs, missing functions, API compatibility gaps, and breaking changes are expected. Verify everything on your own hardware before relying on it.

**RK3572** · [Native runtime and Docker setup](#run-minicpm5-1b-on-rk3572)

**Start here:** [Quick Start](#quick-start) · [Use Your Own Model](#use-your-own-model) · [Development](#development)

## Quick Start

### Run MiniCPM5-1B on RK3572

Run this on the RK3572 board with Docker and the NPU driver installed.
The image includes the model. You can start it from any directory without
cloning this repository, mounting files or setting environment variables.

```bash
docker run -d --pull=always \
  --name minicpm5 --restart unless-stopped \
  --device=/dev/rknpu3 --device=/dev/dma_heap \
  -p 127.0.0.1:8080:8080 \
  ghcr.io/hanzo-huang/rkllm3-docker/llm/minicpm5-1b:rk3572-w4a16
```

**First start requires internet access.** Each new container downloads
about 7 MB from [Rockchip](https://github.com/airockchip/rknn3-toolkit/tree/141883c8e11b05ef4cca4a69d8a7572c4d855191/rknn3-runtime)
and verifies SHA-256 before starting the server. Review the [RKNN SDK license](https://github.com/airockchip/rknn3-toolkit/blob/141883c8e11b05ef4cca4a69d8a7572c4d855191/LICENSE)
before use. The container needs HTTPS access to raw.githubusercontent.com
and a writable filesystem for setup. Restarts reuse the verified files.

#### Check readiness and send a message

The API listens on the board at `127.0.0.1:8080`. Run these commands on
the same board. Wait for `{"status":"ok"}` before sending a message.
The check retries for up to four minutes. Connection resets can appear while
the runtime downloads. For progress, run `docker logs --tail 30 minicpm5`.

```bash
curl -fsS --retry 120 --retry-all-errors --retry-delay 2 http://127.0.0.1:8080/health
```

```bash
curl -fsS http://127.0.0.1:8080/v1/chat/completions \
  -H 'Content-Type: application/json' \
  -d '{
    "model": "MiniCPM5-1B",
    "messages": [{"role": "user", "content": "中国的首都是哪里？只回答城市名称。"}],
    "temperature": 0,
    "max_tokens": 32,
    "stream": false
  }'
```

Look for `北京` in `choices[0].message.content`. The image defaults to
`CORE_MASK=0x1`, `REASONING=off` and `REASONING_FORMAT=deepseek`.

#### Stop or restart the same container

Use `docker stop minicpm5` to stop it and `docker start minicpm5` to bring it
back without downloading the runtime again. To upgrade an existing installation,
remove the old container with `docker rm minicpm5` after stopping it, then
repeat the run command. This creates a fresh container and downloads the runtime again.

### Run MiniCPM5-2B on RK1820 with runtime 1.2.0

Use an ARM64 host with the RK1820 transfer proxy running and the 1.2.0 runtime files installed. This starts the packaged model on `127.0.0.1:18966`.

```bash
docker run --rm --network host --device=/dev/dma_heap \
  -e BIND_HOST=127.0.0.1 -e PORT=18966 \
  -v /usr/bin/rkllm3-server:/usr/bin/rkllm3-server:ro \
  -v /usr/lib/librknn3_api.so:/usr/lib/librknn3_api.so:ro \
  -v /usr/lib/librknn3_api_rkcp.so:/usr/lib/librknn3_api_rkcp.so:ro \
  ghcr.io/hanzo-huang/rkllm3-docker/llm/minicpm5-2b:rk1820-w4a16-1.2.0
```

Check readiness with `curl -fsS http://127.0.0.1:18966/health`.
For 1B, replace the image with `ghcr.io/hanzo-huang/rkllm3-docker/llm/minicpm5-1b:rk1820-w4a16`.

### Run Gemma 4 on RK3572

For Gemma 4 on RK3572, use the bundled 1.1.0 runtime.

```bash
docker run --rm --device=/dev/rknpu3 --device=/dev/dma_heap \
  -v /proc/device-tree/compatible:/proc/device-tree/compatible:ro \
  -p 127.0.0.1:18080:8080 -e CORE_MASK=0x1 -e N_PREDICT=48 \
  ghcr.io/hanzo-huang/rkllm3-docker/llm/gemma-4-e2b-it:rk3572-w4a16
```

## Purpose

Run pre-converted RKNN3 LLM models on RK3572 and RK1820/RK1828 in reproducible ARM64 containers. Each model image includes the device-specific graph, weights, tokenizer and embedding table.

## What's Included

- ARM64 environment image containing `rkllm3-server` and the RKNN3 v1.1.0 userspace runtime
- Model-specific images for RK1820, RK1828, and RK3572
- OpenAI-compatible chat completions and streaming responses
- Model-free runtime for host-mounted custom models
- SHA-256 verification for every downloaded model artifact
- GitHub Actions workflows for environment and model images

For 1.1.0 images, the RK182x runtime is extracted from Rockchip's Debian package. RK3572 uses checksum-verified native libraries from a pinned Rockchip SDK revision. Downloaded native libraries and Python wheels are not committed to this repository.

## Bundled Versions

These versions apply to the 1.1.0 images. For 1.2.0, follow the chip-specific [Quick Start](#quick-start).

- RKNN3 runtime: `v1.1.0`
- RKLLM3 server: `v1.1.0p1`
- Runtime package: `rknn3-rk182x-m2_1.1.0_arm64.deb`

The Toolkit version used to convert each model is stored in its model definition and published as `io.rknn3.toolkit.version` on the image.

## Host Setup

### RK1820 and RK1828 with runtime 1.1.0

For 1.2.0, use [Quick Start](#quick-start) for your chip.

- A Linux ARM64 host connected to an RK1820 or RK1828 PCIe accelerator
- Docker Engine with permission to access `/dev`
- The RKNN3 v1.1.0 Debian package installed on the host
- `rknn3.service` running on the host
- Enough RAM for the selected model

Install the package and start Rockchip's transfer proxy:

```bash
sudo dpkg -i rknn3-rk182x-m2_1.1.0_arm64.deb
sudo apt-get -f install
sudo systemctl enable --now rknn3.service
```

Verify the host runtime:

```bash
systemctl is-active rknn3.service
ls /dev/pcie-rkep-*
```

The container uses `--network host` because `rkllm3-server` connects to the host's abstract Unix socket, `@transfer_proxy3`. The `/dev` mount provides the DMA devices used by the client runtime.

## Configured Model Images

Images follow the same naming convention as `rkllm-docker`:

```text
ghcr.io/hanzo-huang/rkllm3-docker/<model-kind>/<model-id>:<platform>-<quantization>
```

| Model and runtime | RK1820 W4A16 | RK1828 W4A16 | RK3572 W4A16 | Image ID |
| --- | :---: | :---: | :---: | --- |
| [MiniCPM5-1B](https://huggingface.co/HanzoHuang/MiniCPM5-1B-RKNN3) · 1.2.0 | `rk1820-w4a16` | — | `rk3572-w4a16` | `minicpm5-1b` |
| [MiniCPM5-2B](https://huggingface.co/HanzoHuang/MiniCPM5-2B-RKNN3/tree/main/RK1820/w4a16) · 1.2.0 | `rk1820-w4a16-1.2.0` | — | — | `minicpm5-2b` |
| [MiniCPM5-2B](https://huggingface.co/HanzoHuang/MiniCPM5-2B-RKNN3) · 1.1.0 | `rk1820-w4a16` | `rk1828-w4a16` | — | `minicpm5-2b` |
| [Gemma 4 E2B IT (text)](https://github.com/Hanzo-Huang/rkllm3-docker/pkgs/container/rkllm3-docker%2Fllm%2Fgemma-4-e2b-it) · 1.1.0 | — | — | `rk3572-w4a16` | `gemma-4-e2b-it` |

Use `ghcr.io/hanzo-huang/rkllm3-docker/llm/<image-id>:<tag>` with the exact tag above.
The original 2B RK1820 and RK1828 packages share weights on 1.1.0 only.
RK1820 1.2.0 images require a matching host runtime.

Model licenses and usage restrictions are determined by their original authors. Review them before deployment or redistribution.

## Test Matrix

| Platform | Image | Status | Notes |
| --- | --- | --- | --- |
| RK1820 | `minicpm5-1b:rk1820-w4a16` | Tested | 1.2.0 proxy, text inference passed. |
| RK1820 | `minicpm5-2b:rk1820-w4a16-1.2.0` | Tested | 1.2.0 proxy, text and six synthetic tool checks passed. |
| RK3572 | `minicpm5-1b:rk3572-w4a16` | Tested | Native 1.2.0, text inference passed. |
| RK1820 | `minicpm5-2b:rk1820-w4a16` | Tested | Host-proxy path verified on the target board. |
| RK1828 | `minicpm5-2b:rk1828-w4a16` | Configured | Uses its device-specific `.rknn` graph. |
| RK3572 | `gemma-4-e2b-it:rk3572-w4a16` | Tested | Published GHCR image tested separately on the board using RKNN3 1.1.0. |

All published images target `linux/arm64`. They do not perform RK182x inference on x86-64, macOS, or Windows hosts.

## Use Your Own Model

Mount the converted artifacts into the model-free image:

```bash
sudo docker run --rm -it \
  --name rkllm3 \
  --privileged \
  --network host \
  -v /dev:/dev \
  -v /absolute/path/to/models:/app/models:ro \
  -e MODEL_FILE=my-model.rknn \
  -e WEIGHT_FILE=my-model.weight \
  -e VOCAB_FILE=my-model.tokenizer.gguf \
  -e EMBED_FILE=my-model.embed.bin \
  -e MODEL_ALIAS=my-model \
  ghcr.io/hanzo-huang/rkllm3-docker:env-latest
```

Replace the host path and filenames with values for your model. The container exits with a clear error when a required artifact is missing.

`WEIGHT_FILE` and `EMBED_FILE` are optional. For tie-word, multimodal, encrypted, multi-card, or other configurations, append the corresponding official `rkllm3-server` arguments after `serve`:

```bash
sudo docker run --rm -it \
  --privileged \
  --network host \
  -v /dev:/dev \
  -v /absolute/path/to/models:/app/models:ro \
  -e MODEL_FILE=tie-word-model.rknn \
  -e VOCAB_FILE=model.tokenizer.gguf \
  ghcr.io/hanzo-huang/rkllm3-docker:env-latest \
  serve --tie-word-embedding 1
```

Set `PARAMS_FILE` to load an `rkllm3-server` JSON configuration from `/app/models`.

## Configuration

| Variable | Default | Purpose |
| --- | --- | --- |
| `MODEL_DIR` | `/app/models` | Directory containing model artifacts inside the container. |
| `MODEL_FILE` | empty | LLM `.rknn` filename or absolute path. |
| `WEIGHT_FILE` | empty | External `.weight` filename or absolute path. |
| `VOCAB_FILE` | empty | Tokenizer `.gguf` filename or absolute path. |
| `EMBED_FILE` | empty | Embedding `.bin` filename or absolute path. |
| `MODEL_ALIAS` | empty | Public model name returned by the API. |
| `PARAMS_FILE` | empty | JSON configuration for one or more models. |
| `PORT` | `8080` | HTTP server port. |
| `CTX_SIZE` | server default | Prompt context size. |
| `N_PREDICT` | server default | Default number of generated tokens. |
| `CORE_MASK` | automatic | NPU core mask. |
| `DEVICE_ID` | automatic | RK182x device ID. |
| `LOG_LEVEL` | server default | RKLLM3 server log level. |

Sampling variables `TEMPERATURE`, `TOP_K`, `TOP_P`, `REPEAT_PENALTY`, `PRESENCE_PENALTY`, and `FREQUENCY_PENALTY` are also passed to `rkllm3-server` when set.

Additional server arguments can be appended after `serve`. See Rockchip's [`rkllm3-server` documentation](https://github.com/airockchip/rknn3-toolkit/tree/main/rknn3-runtime/rkllm3-server) for all supported options.

## Repository Structure

```text
.
├── .github/workflows/
│   ├── build-env-image.yml
│   └── build-model-images.yml
├── docker/
│   ├── Dockerfile
│   ├── Dockerfile.model
│   └── entrypoint.sh
├── models/
│   ├── llm/minicpm5-1b/
│   │   ├── rk1820/w4a16.env
│   │   └── rk3572/w4a16.env
│   └── llm/minicpm5-2b/
│       ├── rk1820/w4a16-1.2.0.env
│       ├── rk1820/w4a16.env
│       └── rk1828/w4a16.env
└── runtime/
    └── rknn3-rk182x-m2_1.1.0_arm64.deb
```

## Development

### Build the runtime image

On an ARM64 machine:

```bash
docker build \
  -t rkllm3:env-latest \
  -f docker/Dockerfile \
  .
```

From another architecture:

```bash
docker buildx build \
  --platform linux/arm64 \
  -t rkllm3:env-latest \
  -f docker/Dockerfile \
  --load .
```

### Add a Model Image

Create a definition using this path:

```text
models/llm/<model-id>/<platform>/<quantization>.env
```

Each definition records URLs, filenames, and SHA-256 checksums for the `.rknn`, `.weight`, tokenizer, and embedding artifacts. Use the corresponding `MODEL`, `WEIGHT`, `VOCAB` and `EMBED` fields in an existing definition as a template. For RK3572, pin `HF_REVISION` and set `VALIDATION_STATUS=passed` only after hardware testing. For 1.2.0, specify `HOST_RUNTIME_TAG` for the correct native or proxy launcher.

Use **Build model images** for RK182x and **Publish RK3572 model** for native packages. README-only pushes skip image builds.

## Limitations

- RK182x hosts must run the version-matched RKNN3 transfer proxy.
- RK182x containers require host networking to reach `@transfer_proxy3`.
- RK1820 and RK1828 require their corresponding converted `.rknn` files.
- MiniCPM5-1B was unreliable for tool calls. The 2B model guessed which light to operate on an ambiguous request. Confirm the device and action before execution.
- MiniCPM-V is experimental and has no published package here.
- MiniCPM5-2B is configured for RK182x. Gemma 4 E2B IT text inference is configured for RK3572. Qwen board tests currently fail with NPU timeouts.
- This project packages Rockchip's basic server and does not add a separate Python API layer.

## Feedback

Issues and test results are welcome in the GitHub repository. For RKNN3 conversion and runtime behavior, also consult Rockchip's [rknn3-toolkit](https://github.com/airockchip/rknn3-toolkit) and [rknn3-model-zoo](https://github.com/airockchip/rknn3-model-zoo).
