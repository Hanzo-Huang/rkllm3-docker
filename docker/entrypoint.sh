#!/usr/bin/env bash
set -euo pipefail

resolve_model_path() {
    case "$1" in
        /*) printf '%s\n' "$1" ;;
        *) printf '%s/%s\n' "${MODEL_DIR:-/app/models}" "$1" ;;
    esac
}

require_file() {
    if [[ ! -f "$1" ]]; then
        echo "RKNN3 model artifact not found: $1" >&2
        exit 1
    fi
}

if [[ "${1:-serve}" != "serve" ]]; then
    exec "$@"
fi
shift || true
extra_args=("$@")

if ! grep -q transfer_proxy3 /proc/net/unix 2>/dev/null; then
    echo "RKNN3 host proxy is not visible." >&2
    echo "Start rknn3.service on the host and run Docker with --network host." >&2
    exit 1
fi

if [[ -n "${PARAMS_FILE:-}" ]]; then
    params_path="$(resolve_model_path "$PARAMS_FILE")"
    require_file "$params_path"
    exec /usr/bin/rkllm3-server --params-file "$params_path"
fi

if [[ -z "${MODEL_FILE:-}" || -z "${VOCAB_FILE:-}" ]]; then
    echo "MODEL_FILE and VOCAB_FILE are required." >&2
    exit 1
fi

model_path="$(resolve_model_path "$MODEL_FILE")"
vocab_path="$(resolve_model_path "$VOCAB_FILE")"
require_file "$model_path"
require_file "$vocab_path"

server_args=(
    -m "$model_path"
    --vocab "$vocab_path"
    --host 0.0.0.0
    --port "${PORT:-8080}"
)

if [[ -n "${WEIGHT_FILE:-}" ]]; then
    weight_path="$(resolve_model_path "$WEIGHT_FILE")"
    require_file "$weight_path"
    server_args+=(--weight "$weight_path")
fi
if [[ -n "${EMBED_FILE:-}" ]]; then
    embed_path="$(resolve_model_path "$EMBED_FILE")"
    require_file "$embed_path"
    server_args+=(--embed "$embed_path")
fi

[[ -z "${MODEL_ALIAS:-}" ]] || server_args+=(--alias "$MODEL_ALIAS")
[[ -z "${CORE_MASK:-}" ]] || server_args+=(--core-mask "$CORE_MASK")
[[ -z "${DEVICE_ID:-}" ]] || server_args+=(--device-id "$DEVICE_ID")
[[ -z "${CTX_SIZE:-}" ]] || server_args+=(-c "$CTX_SIZE")
[[ -z "${N_PREDICT:-}" ]] || server_args+=(-n "$N_PREDICT")
[[ -z "${TEMPERATURE:-}" ]] || server_args+=(--temp "$TEMPERATURE")
[[ -z "${TOP_K:-}" ]] || server_args+=(--top-k "$TOP_K")
[[ -z "${TOP_P:-}" ]] || server_args+=(--top-p "$TOP_P")
[[ -z "${REPEAT_PENALTY:-}" ]] || server_args+=(--repeat-penalty "$REPEAT_PENALTY")
[[ -z "${PRESENCE_PENALTY:-}" ]] || server_args+=(--presence-penalty "$PRESENCE_PENALTY")
[[ -z "${FREQUENCY_PENALTY:-}" ]] || server_args+=(--frequency-penalty "$FREQUENCY_PENALTY")
[[ -z "${REASONING:-}" ]] || server_args+=(--reasoning "$REASONING")
[[ -z "${REASONING_FORMAT:-}" ]] || server_args+=(--reasoning-format "$REASONING_FORMAT")
[[ -z "${LOG_LEVEL:-}" ]] || server_args+=(--log-level "$LOG_LEVEL")

exec /usr/bin/rkllm3-server "${server_args[@]}" "${extra_args[@]}"
