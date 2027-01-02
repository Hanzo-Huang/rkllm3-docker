# RK182x with host runtime 1.2.0

This optional ARM64 launcher uses the existing RK182x PCIe proxy and the
host's installed 1.2.0 binaries. It packages no Rockchip SDK. Use a model
compiled for the verified card SKU with Toolkit 1.2.0. Keep the existing
1.1.0 images on their matching hosts. RK3572 uses its separate native image.

Build locally from the repository root and run a verified model directory.
Adjust MODEL to the common basename and ARTIFACTS to its absolute directory.
The HTTP listener defaults to host loopback on port 18962. No privileged
container, PCIe device passthrough or service restart is required.

```bash
docker build -f docker/Dockerfile.host12 -t rkllm3:host12 .
MODEL=MiniCPM5-1B
ARTIFACTS=/absolute/path/to/verified/rk1820
docker run --rm --network host --device=/dev/dma_heap -e PORT=18962 \
  -v /usr/bin/rkllm3-server:/usr/bin/rkllm3-server:ro \
  -v /usr/lib/librknn3_api.so:/usr/lib/librknn3_api.so:ro \
  -v /usr/lib/librknn3_api_rkcp.so:/usr/lib/librknn3_api_rkcp.so:ro \
  -v "$ARTIFACTS:/app/models:ro" \
  -e MODEL_FILE="$MODEL.rknn" -e WEIGHT_FILE="$MODEL.weight" \
  -e VOCAB_FILE="$MODEL.tokenizer.gguf" -e EMBED_FILE="$MODEL.embed.bin" \
  -e MODEL_ALIAS="$MODEL" -e REASONING=off -e REASONING_FORMAT=deepseek -e CTX_SIZE=1024 rkllm3:host12
```

The launcher workflow tags each build with env-rk182x-host-1.2.0- followed
by the full Git commit. New proxy model definitions require this tag in
HOST_RUNTIME_TAG and VALIDATION_STATUS=passed before a model image build.
Keep the DMA heap device and the same three runtime mounts for packaged models.
For MiniCPM5-2B set MODEL=MiniCPM5-2B and select its 1.2.0 directory.
The deepseek response format removed empty thinking tags during the voice probes.

此镜像只包含启动脚本，运行时使用宿主机已安装的 1.2.0 服务和动态库。
请核对加速卡型号、可用显存及模型版本。默认仅在本机监听，测试无需关闭其他服务。
