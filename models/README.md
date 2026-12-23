# Model definitions

Model metadata follows the same layout as `rkllm-docker`:

```text
models/<model-kind>/<model-id>/<platform>/<quantization>.env
```

An RKNN3 LLM definition records the four artifacts required by `rkllm3-server`:

```dotenv
MODEL_URL=https://example.com/RK1820/model.rknn
MODEL_FILE=model.rknn
MODEL_SHA256=lowercase-sha256

WEIGHT_URL=https://example.com/model.weight
WEIGHT_FILE=model.weight
WEIGHT_SHA256=lowercase-sha256

VOCAB_URL=https://example.com/model.tokenizer.gguf
VOCAB_FILE=model.tokenizer.gguf
VOCAB_SHA256=lowercase-sha256

EMBED_URL=https://example.com/model.embed.bin
EMBED_FILE=model.embed.bin
EMBED_SHA256=lowercase-sha256

RKNN3_TOOLKIT_VERSION=1.1.0
MODEL_ALIAS=model-name
```

The build workflow downloads every artifact into `models/.build/`, verifies its SHA-256 checksum, and copies it into a model-specific image based on the model-free runtime.

The MiniCPM5-2B definitions intentionally reference the same weight, tokenizer, and embedding URLs for RK1820 and RK1828. Only the `.rknn` graph is target-specific.

Published model images use:

```text
ghcr.io/<owner>/<repo>/<model-kind>/<model-id>:<platform>-<quantization>
```

## RK3572 native packages

RK3572 definitions use `ARTIFACT_SOURCE=build-server`, filenames, and
SHA-256 checksums. The **Publish RK3572 model** workflow reads the converted
files on Seeed-Dev and publishes them directly to GHCR, sharing the native
environment image layers. The RK182x URL-based workflow skips these
definitions. See [RK3572 usage and validation](../docs/rk3572.md).
