# Hugging Face-backed RK3572 publication

All six Gemma 4 deployment artifacts were uploaded by
[GitHub Actions](https://github.com/Hanzo-Huang/rkllm3-docker/actions/runs/51494735309)
from Seeed-Dev to [Hugging Face](https://huggingface.co/HanzoHuang/Gemma-4-E2B-it-RKNN3/tree/a249225cc892affb2d5ac02570fdfc235d2ce0de/RK3572/w4a16).
The public checksum manifest matches every committed artifact checksum.

The [environment build](https://github.com/Hanzo-Huang/rkllm3-docker/actions/runs/51495236908)
and [model publication](https://github.com/Hanzo-Huang/rkllm3-docker/actions/runs/51495326644)
both passed. The model publisher ran on a fresh GitHub-hosted Ubuntu runner,
downloaded all six pinned public Hub files without a Hub credential, verified
their hashes, and reused all seven filesystem layers when publishing GHCR.
No build-server path or connection was configured for that job.

Published and board-tested digest:
`sha256:7b67bc59458d456695af3767baffa58134683064c2828c6767413987f61573e2`.
The board pulled this exact digest from GHCR over Ethernet. Its image labels
identify the Hub repository and revision. An isolated API test passed with
25 generated tokens, 8.68 decode tokens/s and 1.459 GiB container RAM.
The answer named Paris and the Eiffel Tower. A leading `<|im_end|>` marker
is preserved in the response. YOLO was stopped during the test and restored
afterward; no simultaneous NPU tests or reboot occurred.

`hosted-job.json` records the hosted runner and successful job result;
`actions-publication.txt` records checksum checks and blob reuse;
`pull.txt`, `identity.json`, `labels.json`, and the API/runtime files record
board validation. These are short smoke tests, not stability benchmarks.
