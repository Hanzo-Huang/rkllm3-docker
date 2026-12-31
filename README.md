# RKLLM3 Docker

Run pre-converted RKNN3 LLM models on RK3572 boards and RK1820/RK1828 PCIe accelerators through Rockchip's OpenAI-compatible HTTP API. RK3572 uses the native NPU runtime; RK182x uses the host transfer proxy.

[![Build environment image](https://github.com/Hanzo-Huang/rkllm3-docker/actions/workflows/build-env-image.yml/badge.svg)](https://github.com/Hanzo-Huang/rkllm3-docker/actions/workflows/build-env-image.yml)
![Platform](https://img.shields.io/badge/platform-Linux%20ARM64-blue)
![Project status](https://img.shields.io/badge/status-personal%20testing-orange)

RKLLM3 Docker packages Rockchip's `rkllm3-server`, the matching RKNN3 v1.1.0 runtime, and pre-converted model artifacts into `linux/arm64` images. RK182x hosts run Rockchip's transfer proxy. RK3572 containers access `/dev/rknpu3` directly.

> [!IMPORTANT]
> This repository **runs and packages pre-converted RKNN3 models**. Model conversion is performed with Rockchip's RKNN3 toolchain before using this project.

> [!WARNING]
> **Personal testing project:** This is not a stable release or a complete RKNN3 platform. Bugs, missing functions, API compatibility gaps, and breaking changes are expected. Verify everything on your own hardware before relying on it.

**RK3572:** [Native runtime, Gemma 4 validation, and Docker usage](docs/rk3572.md).

**Start here:** [Quick Start](#quick-start) · [Use Your Own Model](#use-your-own-model) · [Development](#development)

## Quick Start

### Run MiniCPM5-2B

The following image runs MiniCPM5-2B W4A16 on RK1820:

```bash
sudo docker run --rm -it \
  --name rkllm3 \
  --privileged \
  --network host \
  -v /dev:/dev \
  ghcr.io/hanzo-huang/rkllm3-docker/llm/minicpm5-2b:rk1820-w4a16
```

> [!NOTE]
> On RK1828, use the image tag `rk1828-w4a16`. Models compiled for RK1820 and RK1828 are not interchangeable.

The host must have the RKNN3 v1.1.0 package installed and `rknn3.service` running. See [Host Setup](#host-setup) for the one-time preparation.

## Purpose

Run pre-converted RKNN3 LLM models on RK3572 and RK1820/RK1828 in reproducible ARM64 containers. Each model image bundles the matching runtime, device-specific `.rknn` graph, shared weight file, tokenizer, embedding table, and HTTP server so it can be started with one Docker command.

## What's Included

- ARM64 environment image containing `rkllm3-server` and the RKNN3 v1.1.0 userspace runtime
- Model-specific images for RK1820, RK1828, and RK3572
- OpenAI-compatible chat completions and streaming responses
- Model-free runtime for host-mounted custom models
- SHA-256 verification for every downloaded model artifact
- GitHub Actions workflows for environment and model images

The RK182x runtime is extracted from Rockchip's Debian package. RK3572 uses checksum-verified native libraries from a pinned Rockchip SDK revision. Downloaded native libraries and Python wheels are not committed to this repository.

## Bundled Versions

- RKNN3 runtime: `v1.1.0`
- RKLLM3 server: `v1.1.0p1`
- Runtime package: `rknn3-rk182x-m2_1.1.0_arm64.deb`

The Toolkit version used to convert each model is stored in its model definition and published as `io.rknn3.toolkit.version` on the image.

## Host Setup

### Requirements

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

| LLM model | RK1820 W4A16 | RK1828 W4A16 | RK3572 W4A16 | Model repository |
| --- | :---: | :---: | :---: | --- |
| MiniCPM5-2B | ✅ | ✅ | — | [HanzoHuang/MiniCPM5-2B-RKNN3](https://huggingface.co/HanzoHuang/MiniCPM5-2B-RKNN3) |
| Gemma 4 E2B IT (text) | — | — | ✅ | [GHCR package](https://github.com/Hanzo-Huang/rkllm3-docker/pkgs/container/rkllm3-docker%2Fllm%2Fgemma-4-e2b-it) |

The RK1820 and RK1828 `.rknn` files are device-specific. The W4A16 weight, tokenizer, and embedding files are shared by both images and stored once in the Hugging Face repository.

Model image tags use `<platform>-<quantization>`. The model-free environment uses `env-latest`, the runtime version tag `1.1.0`, or an immutable commit tag.

Model licenses and usage restrictions are determined by their original authors. Review them before deployment or redistribution.

## Test Matrix

| Platform | Image | Status | Notes |
| --- | --- | --- | --- |
| RK1820 | `rk1820-w4a16` | Tested | Host-proxy path verified on the target board. |
| RK1828 | `rk1828-w4a16` | Configured | Uses its device-specific `.rknn` graph. |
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
│   ├── README.md
│   └── llm/minicpm5-2b/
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

Each definition records URLs, filenames, and SHA-256 checksums for the `.rknn`, `.weight`, tokenizer, and embedding artifacts. See [models/README.md](models/README.md) for the complete format.

Use **Actions → Build model images** to build every definition, one model, or one exact platform and quantization.

## Limitations

- RK182x hosts must run the version-matched RKNN3 transfer proxy.
- RK182x containers require host networking to reach `@transfer_proxy3`.
- RK1820 and RK1828 require their corresponding converted `.rknn` files.
- MiniCPM5-2B is configured for RK182x. Gemma 4 E2B IT text inference is configured for RK3572. Qwen board tests currently fail with NPU timeouts; see the RK3572 validation report.
- This project packages Rockchip's basic server and does not add a separate Python API layer.

## Feedback

Issues and test results are welcome in the GitHub repository. For RKNN3 conversion and runtime behavior, also consult Rockchip's [rknn3-toolkit](https://github.com/airockchip/rknn3-toolkit) and [rknn3-model-zoo](https://github.com/airockchip/rknn3-model-zoo).

[RK182x host runtime 1.2.0 launcher](docs/rk182x-host12.md) uses read-only host mounts and a loopback listener.
