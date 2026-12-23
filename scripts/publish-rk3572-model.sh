#!/usr/bin/env bash
set -euo pipefail
: "${GHCR_TOKEN:?}" "${GHCR_USER:?}" "${GITHUB_REPOSITORY:?}" "${GITHUB_SHA:?}" "${RUNNER_TEMP:?}" "${ARTIFACT_DIR:?}"
source models/llm/gemma-4-e2b-it/rk3572/w4a16.env
registry="ghcr.io/${GITHUB_REPOSITORY,,}"
base="$registry:${BASE_TAG:-env-rk3572-1.1.0}"
image="$registry/llm/gemma-4-e2b-it:rk3572-w4a16"
work=$(mktemp -d "$RUNNER_TEMP/rk3572-publish.XXXXXX")
cleanup() { rm -rf "$work"; }
trap cleanup EXIT
export DOCKER_CONFIG="$work/auth"
mkdir -p "$DOCKER_CONFIG"
curl -fsSL --retry 3 https://github.com/google/go-containerregistry/releases/download/v0.22.1/go-containerregistry_Linux_x86_64.tar.gz -o "$work/crane.tar.gz"
printf '%s  %s\n' 0ab7a1d6932a213aed964ce97666c3077fe691c8606413674a8b3e0b9ec4cda0 "$work/crane.tar.gz" | sha256sum -c
tar -xzf "$work/crane.tar.gz" -C "$work" crane
crane="$work/crane"
printf '%s' "$GHCR_TOKEN" | "$crane" auth login ghcr.io --username "$GHCR_USER" --password-stdin
files=()
args=()
for name in MODEL WEIGHT VOCAB EMBED ROPE EMBED_PLE; do
    file_var="${name}_FILE" sha_var="${name}_SHA256"
    file=${!file_var} sha=${!sha_var}
    [[ "$file" =~ ^[A-Za-z0-9][A-Za-z0-9._-]*$ ]]
    [[ "$sha" =~ ^[a-f0-9]{64}$ ]]
    printf '%s  %s\n' "$sha" "$ARTIFACT_DIR/$file" | sha256sum -c
    files+=("$file")
    args+=(--env "$file_var=$file")
done
tar -C "$ARTIFACT_DIR" --sort=name --mtime=@0 --owner=0 --group=0 --mode='u=rw,go=r' \
    --transform='s,^,app/models/,' -I "gzip -1" -cf "$work/model-layer.tar.gz" "${files[@]}"
"$crane" mutate "$base" --platform linux/arm64 --append "$work/model-layer.tar.gz" \
    "${args[@]}" --env "MODEL_ALIAS=$MODEL_ALIAS" --env "EMBED_MMAP=$EMBED_MMAP" \
    --env CTX_SIZE=1024 --env N_PREDICT=48 --env TEMPERATURE=0 --env REASONING=off \
    --env CORE_MASK=0x1 --env TARGET_PLATFORM=rk3572 --env QUANTIZATION=w4a16 \
    --env "RKNN3_TOOLKIT_VERSION=$RKNN3_TOOLKIT_VERSION" \
    --label "org.opencontainers.image.source=https://github.com/$GITHUB_REPOSITORY" \
    --label "org.opencontainers.image.revision=$GITHUB_SHA" \
    --label io.rknn3.target.platform=rk3572 --label io.rknn3.quantization=w4a16 \
    --label "io.rknn3.toolkit.version=$RKNN3_TOOLKIT_VERSION" \
    --tag "$image-$GITHUB_SHA"
"$crane" tag "$image-$GITHUB_SHA" rk3572-w4a16
"$crane" digest "$image-$GITHUB_SHA" | tee "$RUNNER_TEMP/rk3572-model.digest"
if [[ -n "${GITHUB_STEP_SUMMARY:-}" ]]; then
    printf 'Published `%s`\n\nDigest: `%s`\n' "$image" "$(cat "$RUNNER_TEMP/rk3572-model.digest")" >> "$GITHUB_STEP_SUMMARY"
fi
