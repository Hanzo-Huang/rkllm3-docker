# Additional RK3572 diagnostics

All board tests ran individually over Ethernet, with the YOLO container stopped
and restored afterward. No reboot, driver change, or RKNN3 1.2 upgrade occurred.
Userspace: Toolkit/API 1.1.0; Server 1.1.0p1. Installed kernel driver: rknpu3 1.1.3.

| Test | Result |
| --- | --- |
| Qwen3 0.6B W8A16 | Decode failed after 2 tokens, native ret=-5 |
| Gemma3 270M IT W8A16 | Decode failed after 2 tokens, native ret=-5 |
| Gemma3 W4A16 grouped INT4 full-attention KV | Decode failed after 2 tokens, native ret=-5 |
| Qwen3.5 matched prefill8 graph/weight, explicit 8-token chunks | First prefill chunk failed |
| Qwen3.5 matched original graph/weight, explicit 1/8-token chunks | First prefill chunk failed |
| Qwen3.5 automatic / non-cacheable manual internal memory | First prefill chunk failed |

`chunked-test.cc` is the direct API reproducer, compiled against the pinned
SDK header and Model Zoo tokenizer static library. The valid chunk logs are
included. Exploratory tests that mixed graph and weight variants are excluded;
those comparisons are invalid and were rerun with matched pairs.

Conversion recipe diffs are relative to the build server's original RK3572
export scripts. These variants remain diagnostic artifacts, not released models.

## Automatic publication

Commit `4352ceeaf89bd13931a29a4084c6e6e769d00c15` automatically completed
the [environment build](https://github.com/Hanzo-Huang/rkllm3-docker/actions/runs/51490126241)
and [validated-model publication](https://github.com/Hanzo-Huang/rkllm3-docker/actions/runs/51490233182).
Both discovery and the Gemma 4 publish job succeeded. All seven filesystem
layers were reused, including model layer
`sha256:b2d10733e476647d42f709a457fa450e69c43a179ce06c4afee708c74c6d6850`.
The new image digest is
`sha256:ca55f0b801ec5317783444201e671a2fc968f6cc70b7341a86b2ade058ee7acc`.
Its image config changed; its filesystem layers are the same as the previously
board-tested published image.

Pulling the new digest on the board failed before download with a GHCR
connection reset. Seeed-Dev also failed HTTPS handshakes to GHCR at this time.
The new digest therefore has not yet passed a board retest. The earlier published
digest remains installed on the board. No failed Qwen/Gemma3 model was published.

The installed earlier published digest passed another isolated API test after
all these failures: 25 generated tokens, a complete Paris/Eiffel Tower answer,
and 1.445 GiB container RAM usage. See `published-final-cached.*` for evidence.
The YOLO service was restored afterward. This test does not substitute for
pulling and retesting the new image digest once registry connectivity returns.
