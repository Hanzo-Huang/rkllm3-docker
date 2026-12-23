from copy import deepcopy
from pathlib import Path
from rknn.api import RKNN, DEFAULT_RKNN_LLM_CONFIG
root=Path.home()/'hanzos_workspace/rk3572-llm'
config=deepcopy(DEFAULT_RKNN_LLM_CONFIG)
a=config['attention_config'][0]
a.update(kvcache_buffer_len=1024,max_position_embeddings=1024,kvcache_dtype='Int4_to_F16',kvcache_store_method='GroupQuant',kvcache_group_size=16,kvcache_residual_depth=64,position_embeddings_host_storage=True)
r=RKNN(verbose=True)
r.config(target_platform='rk3572',profile_mode=False,dynamic_input=[[[1,1],[1,1],[1,1],[1]],[[1,128],[1,128],[1,128],[1]]],quantized_dtype='w4a16',quantized_algorithm='normal',quantized_method='group32',llm_config=config)
assert r.load_llm(model=str(root/'out/qwen3/qwen3-0.6b.onnx'),config=str(root/'out/qwen3/qwen3-0.6b.config.pkl')) == 0
assert r.build(do_quantization=True) == 0
assert r.export_rknn('qwen3-native-kv.rknn') == 0
r.release()
