#!/usr/bin/env python3
"""Read-only CADWorkbench JSON inventory and independent OCCT B-rep extraction.
No native CADWorkbench installation needed. Does not rebuild or modify a scene.
"""
import argparse
import base64
import hashlib
import json
from pathlib import Path
import re
import tempfile
import shutil

LIMIT = 96 * 1024 * 1024


def unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"Duplicate JSON key: {key}")
        result[key] = value
    return result


def read_scene(path):
    with Path(path).open('rb') as f:
        data = f.read(LIMIT + 1)
    if len(data) > LIMIT:
        raise ValueError('Scene exceeds 96 MiB limit')
    root = json.loads(data, object_pairs_hook=unique_object,
                      parse_constant=lambda v: (_ for _ in ()).throw(ValueError(f'Invalid number: {v}')))
    if not isinstance(root, dict) or not re.fullmatch(r'cadworkbench\.scene\.v(?:[1-9]|1[0-9]|2[0-4])', str(root.get('schema'))) or root.get('units') != 'mm':
        raise ValueError('Unsupported CADWorkbench scene schema or units')
    parts = root.get('parts')
    if not isinstance(parts, list) or len(parts) > 10000:
        raise ValueError('Invalid part inventory')
    seen = set()
    bodies = []
    for i, part in enumerate(parts, 1):
        if not isinstance(part, dict) or not all(isinstance(part.get(k), str) and part[k] for k in ('id', 'name', 'brep')) or part['id'] in seen:
            raise ValueError(f'Invalid or duplicate part at index {i}')
        seen.add(part['id'])
        payload = base64.b64decode(part['brep'], validate=True)
        if not payload.strip():
            raise ValueError(f'Empty B-rep at index {i}')
        filename = f'body_{i:04d}.brep'
        bodies.append(({'index': i, 'id': part['id'], 'name': part['name'],
                        'body_type': part.get('body_type', 'solid'), 'file': filename,
                        'bytes': len(payload), 'sha256': hashlib.sha256(payload).hexdigest()}, payload))
    return {'schema': root['schema'], 'units': 'mm', 'source_sha256': hashlib.sha256(data).hexdigest(),
            'body_count': len(bodies), 'bodies': [x[0] for x in bodies],
            'scope': 'Raw per-part B-rep payloads only; no feature history, placement reconstruction, assembly graph or kernel validity certification.'}, bodies


def extract(report, bodies, destination):
    destination = Path(destination).absolute()
    if destination.exists() or destination.is_symlink() or not destination.parent.is_dir():
        raise ValueError('Choose a new output directory under an existing parent')
    stage = Path(tempfile.mkdtemp(prefix='.cadscene-extract-', dir=destination.parent))
    try:
        for row, payload in bodies:
            (stage / row['file']).write_bytes(payload)
        (stage / 'inventory.json').write_text(json.dumps(report, indent=2, ensure_ascii=False)+'\n', encoding='utf-8')
        if destination.exists() or destination.is_symlink():
            raise ValueError('Output destination already exists')
        # reserve a fresh directory exclusively; never replace an existing one
        destination.mkdir()
        try:
            for path in stage.iterdir():
                with (destination / path.name).open('xb') as f:
                    f.write(path.read_bytes())
        except Exception:
            # Leave partial output for diagnosis; never recursively remove user paths.
            raise
    finally:
        shutil.rmtree(stage)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('scene', type=Path)
    parser.add_argument('--extract', type=Path, help='new directory for raw B-rep files and inventory')
    args = parser.parse_args()
    try:
        report, bodies = read_scene(args.scene)
        if args.extract:
            extract(report, bodies, args.extract)
        print(json.dumps(report, indent=2, ensure_ascii=False))
    except (ValueError, OSError, RecursionError) as exc:
        parser.exit(1, f'ERROR: {exc}\n')


if __name__ == '__main__':
    main()
