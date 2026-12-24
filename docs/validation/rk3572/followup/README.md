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
