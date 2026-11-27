"""Verify flat source manifest, historical HF1 provenance and optional Git index."""
from pathlib import Path, PurePosixPath
import argparse
import hashlib
import re
import subprocess

ROOT = Path(__file__).resolve().parent
HIST = ROOT / 'docs/hf1_original_metadata'
HIST_PIN = 'f5a858233b6ad79388165f7d39de4a2670f51aa7ee8523836526464806e13b8d'
MANIFESTS = ('SHA256SUMS.txt', 'SOURCE_MANIFEST_SHA256.txt')
REPLACED = {'README.md', '.gitignore', '.gitattributes'}

def require(condition, message):
    if not condition:
        raise SystemExit('FAIL: ' + message)

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def read_manifest(path):
    rows = {}
    for line in path.read_text(encoding='utf-8').splitlines():
        match = re.fullmatch(r'([a-f0-9]{64})  ([^\\\r\n]+)', line)
        require(match, 'invalid manifest entry')
        digest, name = match.groups()
        rel = PurePosixPath(name)
        require(not rel.is_absolute() and '..' not in rel.parts and ':' not in name and name not in rows, 'unsafe/duplicate path: '+name)
        rows[name] = digest
    require(len({n.casefold() for n in rows}) == len(rows), 'Windows path collision')
    return rows

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--git-index', action='store_true', help='also verify the complete Git index after staging or committing')
    args = parser.parse_args()
    original = read_manifest(HIST / MANIFESTS[0])
    require(len(original) == 928 and all(sha(HIST / m) == HIST_PIN for m in MANIFESTS), 'historical HF1 manifest mismatch')
    for name, digest in original.items():
        path = (HIST if name in REPLACED else ROOT) / name
        require(path.is_file() and sha(path) == digest, 'historical HF1 source mismatch: '+name)
    print('PASS: 925 unchanged original HF1 files and 3 archived original metadata files.')
    digest = sha(ROOT / MANIFESTS[0])
    require(sha(ROOT / MANIFESTS[1]) == digest, 'flat manifest mismatch')
    expected = read_manifest(ROOT / MANIFESTS[0])
    require(set(original).issubset(expected), 'original files omitted')
    require(not set(MANIFESTS).intersection(expected), 'manifest self reference')
    for name, value in expected.items():
        path = ROOT / name
        require(path.is_file() and sha(path) == value, 'flat package file mismatch: '+name)
    expected.update({m: digest for m in MANIFESTS})
    if args.git_index:
        prefix = ['git', '-C', str(ROOT)]
        raw = subprocess.check_output(prefix + ['ls-files', '-z'])
        names = {n for n in raw.decode('utf-8').split('\0') if n}
        require(names == set(expected), 'Git index differs; missing='+str(sorted(set(expected)-names))+' extra='+str(sorted(names-set(expected))))
        for name, value in expected.items():
            data = subprocess.check_output(prefix + ['show', ':'+name])
            require(hashlib.sha256(data).hexdigest() == value, 'Git index byte mismatch: '+name)
        print(f'PASS: all {len(expected)} Git index files match the package.')
    print(f'PASS: flat package {len(expected)-2} tracked hashes plus both manifests; manifest SHA256 {digest}')

if __name__ == '__main__':
    main()
