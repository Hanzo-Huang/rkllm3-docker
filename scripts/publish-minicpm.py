"""Publish only review-pinned artifacts from a validated MiniCPM release manifest."""
import hashlib
import json
import os
from pathlib import Path

from huggingface_hub import CommitOperationAdd, HfApi

ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / 'docs/huggingface'
SOURCES = {
    'MiniCPM5-1B': 'ac83f813ba7da263c51a9f3ec37c2072597e54af',
    'MiniCPM5-2B': 'd51d4c66ed6602a87bb6db31e61f0517e04cac22',
}
EXISTING = 'HanzoHuang/MiniCPM5-2B-RKNN3'
PARENT = '61ec69bbf50536ded14c82fe094ef9ff61905acb'
SUBDIR = 'RK1820/w4a16/'
TARGETS = {
    'rk3576': ('RKLLM', '1.3.1', 'w8a8'),
    'rk3588': ('RKLLM', '1.3.1', 'w8a8'),
    'rk3572': ('RKNN3', '1.2.0', 'w4a16'),
    'rk1820': ('RKNN3', '1.2.0', 'w4a16'),
}


def prepare(manifest, source):
    name = manifest['model']
    revision = SOURCES[name]
    family = manifest['family']
    repo = f'HanzoHuang/{name}-{family}'
    if not manifest['targets']:
        raise ValueError('Missing validated targets')
    if repo == EXISTING and set(manifest['targets']) != {'rk1820'}:
        raise ValueError('Only RK1820 is validated for the 2B update')
    operations = []
    for chip, result in manifest['targets'].items():
        engine, version, quant = TARGETS[chip]
        if family != engine or result['runtime'] != version or result['inference'] != 'passed':
            raise ValueError('Unvalidated runtime or target')
        if family == 'RKLLM':
            expected = {f'{name}_{chip.upper()}_{quant}.rkllm'}
            prefix = chip.upper()
        else:
            expected = {f'{name}.{ext}' for ext in ('rknn', 'weight', 'tokenizer.gguf', 'embed.bin')}
            prefix = f'{chip.upper()}/{quant}'
        if set(result['files']) != expected:
            raise ValueError('Unexpected package layout')
        folder = source / name / chip
        if (folder / 'provenance.txt').read_text().splitlines()[0] != f'{name} {revision}':
            raise ValueError('Checkpoint revision mismatch')
        sums = []
        for filename, digest in sorted(result['files'].items()):
            path = folder / filename
            if path.is_symlink() or not path.is_file() or not path.stat().st_size:
                raise ValueError(filename)
            with path.open('rb') as f:
                if hashlib.file_digest(f, 'sha256').hexdigest() != digest:
                    raise ValueError(f'Checksum mismatch: {filename}')
            operations.append(CommitOperationAdd(path_in_repo=f'{prefix}/{filename}', path_or_fileobj=path))
            sums.append(f'{digest}  {filename}\n')
        operations.append(CommitOperationAdd(path_in_repo=f'{prefix}/SHA256SUMS', path_or_fileobj=''.join(sums).encode()))
    card = (DOCS / f'{name}-{family}.md').read_bytes()
    notice = f'OpenBMB {name} ({revision}), Apache License 2.0. Modified by quantization and conversion to {family} for Rockchip hardware.\n'
    for filename, data in [('README.md', card), ('NOTICE', notice.encode()), ('LICENSE', (DOCS / 'LICENSE-2.0.txt').read_bytes())]:
        path = SUBDIR + filename if repo == EXISTING else filename
        operations.append(CommitOperationAdd(path_in_repo=path, path_or_fileobj=data))
    return repo, operations


def publish(api, repo, operations):
    if repo == EXISTING:
        info = api.model_info(repo)
        if info.sha != PARENT or any(f.rfilename.startswith(SUBDIR) for f in info.siblings):
            raise RuntimeError('Existing model has changed, review before publishing')
        if any(not op.path_in_repo.startswith(SUBDIR) for op in operations):
            raise RuntimeError('Refusing changes outside the new RK1820 directory')
        parent = PARENT
    elif repo == 'HanzoHuang/MiniCPM5-2B-RKLLM' and api.repo_exists(repo):
        # The first upload lost its runner after creating this empty repository.
        parent = 'b7d16c08e7073732f042e3ecef809fbc56d21e3a'
        info = api.model_info(repo)
        if info.sha != parent or {item.rfilename for item in info.siblings} != {'.gitattributes'}:
            raise RuntimeError('Interrupted release destination changed, review before resuming')
    else:
        if api.repo_exists(repo):
            raise RuntimeError(f'Review existing repository before updating {repo}')
        api.create_repo(repo, private=False)
        parent = api.model_info(repo).sha
    return api.create_commit(repo_id=repo, operations=operations, parent_commit=parent,
                             commit_message='Publish board-tested MiniCPM artifacts')


def main():
    source = Path(os.environ['SOURCE_DIR']).resolve(strict=True)
    jobs = [prepare(m, source) for m in json.loads((DOCS / 'minicpm.json').read_text())
            if m['model'] + '-' + m['family'] == os.environ['PACKAGE']]
    if len(jobs) != 1:
        raise ValueError('No verified packages')
    if os.environ.get("VERIFY_ONLY") == "1":
        print("Verified", jobs[0][0], [op.path_in_repo for op in jobs[0][1]])
        return
    if not os.environ.get("HF_TOKEN"):
        raise RuntimeError("No repository publisher token")
    api = HfApi(token=os.environ['HF_TOKEN'])
    if api.whoami()['name'] != 'HanzoHuang':
        raise RuntimeError('Publisher account mismatch')
    for repo, operations in jobs:
        commit = publish(api, repo, operations)
        print(f'https://huggingface.co/{repo}/tree/{commit.oid}', flush=True)


if __name__ == '__main__':
    main()
