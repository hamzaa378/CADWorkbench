"""Verify Sprint65 candidate integrity, S44 baseline provenance and optional Git index."""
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
    for name in REPLACED:
        require(sha(HIST / name) == original[name], 'archived HF1 metadata mismatch: '+name)
    baseline = ROOT / 'docs/s44_baseline/SHA256SUMS.txt'
    require(sha(baseline) == '3936105e386625ec902df6b1ddc7529e9a1d4f53ffbab9a0e7f67e1a5f3c6038', 'S44 baseline manifest mismatch')
    prior = read_manifest(baseline)
    for old, archived in [('README.md','README.md'),('docs/VERIFIED.md','VERIFIED.md')]:
        require(sha(baseline.parent / archived) == prior[old], 'S44 archived metadata mismatch: '+old)
    s45 = ROOT / 'docs/s45_baseline/SHA256SUMS.txt'
    require(sha(s45) == 'b5df8ea6252e28b8270d54f6c1d6caa6a910e8184e615a20b27210151e84ab75', 'S45 baseline manifest mismatch')
    s45_prior = read_manifest(s45)
    s46 = ROOT / 'docs/s46_baseline/SHA256SUMS.txt'
    require(sha(s46) == 'bf10e57e28989b4806a5ee0fb327ce4e69b7f69ec141068705640ec7173740d9', 'S46 baseline manifest mismatch')
    s46_prior = read_manifest(s46)
    s47 = ROOT / 'docs/s47_baseline/SHA256SUMS.txt'
    require(sha(s47) == 'e1cb12d01ea297017d3ff6f3070c8cf9aae47cf389af6d4a270410f193eb4737', 'S47 baseline manifest mismatch')
    s47_prior = read_manifest(s47)
    s48 = ROOT / 'docs/s48_baseline/SHA256SUMS.txt'
    require(sha(s48) == 'ec5220bbc661c01ea86f029befad7e49cb12c4c224e50cceb8b6b67383828478', 'S48 baseline manifest mismatch')
    s48_prior = read_manifest(s48)
    s49 = ROOT / 'docs/s49_baseline/SHA256SUMS.txt'
    require(sha(s49) == '5e9766a63f612b096d534f2568c55c57da1f0c0ccd2a6b3d6a6677bcbb730a8b', 'S49 baseline manifest mismatch')
    s49_prior = read_manifest(s49)
    s50 = ROOT / 'docs/s50_baseline/SHA256SUMS.txt'
    require(sha(s50) == '9ce0eb2dbc2827434039605e92e3b7e9091f8f17553fec671974f7d4dbc0ae71', 'S50 baseline manifest mismatch')
    s50_prior = read_manifest(s50)
    s51 = ROOT / 'docs/s51_hf2_baseline/SHA256SUMS.txt'
    require(sha(s51) == 'ff767134d41780a11f6f00df7f3241037b0278b43a6abffd878afb4ad41cada0', 'S51 HF2 baseline manifest mismatch')
    s51_prior = read_manifest(s51)
    print('PASS: historical HF1 and S44–S51 HF2 manifest provenance (candidate source differs).')
    digest = sha(ROOT / MANIFESTS[0])
    require(sha(ROOT / MANIFESTS[1]) == digest, 'candidate manifest mismatch')
    expected = read_manifest(ROOT / MANIFESTS[0])
    require(set(prior).issubset(expected), 'S44 files omitted')
    require(set(s45_prior).issubset(expected), 'S45 files omitted')
    require(set(s46_prior).issubset(expected), 'S46 files omitted')
    print('S46 tracked files modified: '+str(sorted(name for name, value in s46_prior.items() if expected[name] != value)))
    print('S45 tracked files modified: '+str(sorted(name for name, value in s45_prior.items() if expected[name] != value)))
    changed = sorted(name for name, value in prior.items() if expected[name] != value)
    print('S44 tracked files modified: '+str(changed))
    require(set(s47_prior).issubset(expected), 'S47 files omitted')
    print('S47 tracked files modified: '+str(sorted(name for name, value in s47_prior.items() if expected[name] != value)))
    require(set(s48_prior).issubset(expected), 'S48 files omitted')
    print('S48 tracked files modified: '+str(sorted(name for name, value in s48_prior.items() if expected[name] != value)))
    require(set(s49_prior).issubset(expected), 'S49 files omitted')
    print('S49 tracked files modified: '+str(sorted(name for name, value in s49_prior.items() if expected[name] != value)))
    require(set(s50_prior).issubset(expected), 'S50 files omitted')
    print('S50 tracked files modified: '+str(sorted(name for name, value in s50_prior.items() if expected[name] != value)))
    require(set(s51_prior).issubset(expected), 'S51 HF2 files omitted')
    print('S51 HF2 tracked files modified: '+str(sorted(name for name, value in s51_prior.items() if expected[name] != value)))
    s52 = ROOT / 'docs/s52_baseline/SHA256SUMS.txt'
    require(sha(s52) == '12cfaf7cfb5955a2032a5864245d4629de6c925d4d71f41ef0aa880b111448b9', 'S52 baseline manifest mismatch')
    s52_prior = read_manifest(s52)
    require(set(s52_prior).issubset(expected), 'S52 files omitted')
    print('S52 tracked files modified: '+str(sorted(name for name, value in s52_prior.items() if expected[name] != value)))
    s53 = ROOT / 'docs/s53_baseline/SHA256SUMS.txt'
    require(sha(s53) == '1a1e25e1126a37a0f5d981642e422a824645e68fe6bea6b4be9342dda92b806d', 'S53 baseline manifest mismatch')
    s53_prior = read_manifest(s53)
    require(set(s53_prior).issubset(expected), 'S53 files omitted')
    print('S53 tracked files modified: '+str(sorted(name for name,value in s53_prior.items() if expected[name]!=value)))
    s54 = ROOT / 'docs/s54_baseline/SHA256SUMS.txt'
    require(sha(s54) == '03a3d2b8a83903a52df05b73a67b00c535858d0820567f0fb3c48485adaa5a31', 'S54 baseline manifest mismatch')
    s54_prior = read_manifest(s54)
    require(set(s54_prior).issubset(expected), 'S54 files omitted')
    print('S54 tracked files modified: '+str(sorted(name for name,value in s54_prior.items() if expected[name]!=value)))
    s55 = ROOT / 'docs/s55_baseline/SHA256SUMS.txt'
    require(sha(s55) == 'e5459d4074db008ea756f0a8a4b53899f624c2ccddd70640501daf860d1f7e44', 'S55 baseline manifest mismatch')
    s55_prior = read_manifest(s55)
    require(set(s55_prior).issubset(expected), 'S55 files omitted')
    print('S55 tracked files modified: '+str(sorted(name for name,value in s55_prior.items() if expected[name]!=value)))
    s60 = ROOT / 'docs/s60_baseline/SHA256SUMS.txt'
    require(sha(s60) == 'e9a1c378bd44135c9eccc87604f47e883ccd038e0e37e0c3ff37440042e2ea47', 'S60 baseline manifest mismatch')
    s60_prior = read_manifest(s60)
    require(set(s60_prior).issubset(expected), 'S60 files omitted')
    print('S60 tracked files modified: '+str(sorted(name for name,value in s60_prior.items() if expected[name]!=value)))
    s61 = ROOT / 'docs/s61_baseline/SHA256SUMS.txt'
    require(sha(s61) == 'c0f70aafd63dd6aeb7297b2c06c8b318fea2492165c7a685bf601002bdbf18bb', 'S61 baseline manifest mismatch')
    s61_prior = read_manifest(s61)
    require(set(s61_prior).issubset(expected), 'S61 files omitted')
    print('S61 tracked files modified: '+str(sorted(name for name,value in s61_prior.items() if expected[name]!=value)))
    s62 = ROOT / 'docs/s62_baseline/SHA256SUMS.txt'
    require(sha(s62) == '914f126bf802021baf89c48a6abc9370b3e6a395fc4b86f8cb963222b81b3457', 'S62 baseline manifest mismatch')
    s62_prior = read_manifest(s62)
    require(set(s62_prior).issubset(expected), 'S62 files omitted')
    print('S62 tracked files modified: '+str(sorted(name for name,value in s62_prior.items() if expected[name]!=value)))
    s63 = ROOT / 'docs/s63_baseline/SHA256SUMS.txt'
    require(sha(s63) == '9c79d85cb1f9fcff0df129362ce5870ee99e8db3d4d926ebf0b215215ff0a84d', 'S63 baseline manifest mismatch')
    s63_prior = read_manifest(s63)
    require(set(s63_prior).issubset(expected), 'S63 files omitted')
    print('S63 tracked files modified: '+str(sorted(name for name,value in s63_prior.items() if expected[name]!=value)))
    s64 = ROOT / 'docs/s64_baseline/SHA256SUMS.txt'
    require(sha(s64) == 'd07c710ad1fa7e8afad84eb7d5f1c8fbc607528bdfab297b9bfffd36c8c4508b', 'S64 baseline manifest mismatch')
    s64_prior = read_manifest(s64)
    require(set(s64_prior).issubset(expected), 'S64 files omitted')
    print('S64 tracked files modified: '+str(sorted(name for name,value in s64_prior.items() if expected[name]!=value)))
    s65 = ROOT / 'docs/s65_original_baseline/SHA256SUMS.txt'
    require(sha(s65) == '1dd325491bc098fc06b230043d3e7039b27b7d3f01c5388234a2a77669392bf5', 'S65 original baseline manifest mismatch')
    require(set(read_manifest(s65)).issubset(expected), 'S65 original files omitted')
    predecessor = ROOT / 'docs/s65_hf1_compilefix1_baseline/SHA256SUMS.txt'
    require(sha(predecessor) == '4f8e4e99418ab75b0309c72870b1db1c70447cc4c0a79be8407a33758fd33c89', 'S65 HF1 CompileFix1 predecessor mismatch')
    require(set(read_manifest(predecessor)).issubset(expected), 'S65 HF1 CompileFix1 files omitted')
    pass1 = ROOT / 'docs/mega_a_pass1_baseline/SHA256SUMS.txt'
    require(sha(pass1) == 'aecb3e2970a947d4d5bf66a270b8a4f20edb299576a962eca76887bb100ce013', 'Mega A pass 1 predecessor mismatch')
    require(set(read_manifest(pass1)).issubset(expected), 'Mega A pass 1 files omitted')
    pass2 = ROOT / 'docs/mega_a_pass2_baseline/SHA256SUMS.txt'
    require(sha(pass2) == '215131c01f54783bc3b59a0f85a34cb32b269c85a43a7f40d0376d2d5e612534', 'Mega A pass 2 predecessor mismatch')
    require(set(read_manifest(pass2)).issubset(expected), 'Mega A pass 2 files omitted')
    pass3 = ROOT / 'docs/mega_a_pass3_baseline/SHA256SUMS.txt'
    require(sha(pass3) == '95bd6bcc7ab548349cfb3bf302b8ab6eaddf8b0e172c5e96df85063a2c990cb9', 'Mega A pass 3 predecessor mismatch')
    require(set(read_manifest(pass3)).issubset(expected), 'Mega A pass 3 files omitted')
    pass4 = ROOT / 'docs/mega_a_pass4_baseline/SHA256SUMS.txt'
    require(sha(pass4) == 'c3f794ef3cf0d8ea0ff17bc092b4ea82db2acd096850311ddc47f86a73d1bf49', 'Mega A pass 4 predecessor mismatch')
    require(set(read_manifest(pass4)).issubset(expected), 'Mega A pass 4 files omitted')
    mega_b1 = ROOT / 'docs/mega_b_pass1_baseline/SHA256SUMS.txt'
    require(sha(mega_b1) == '15885a5964694b6dcfe0680558f9c6d0a70af10788b8df97e99b0c82f9092cdb', 'Mega B pass 1 predecessor mismatch')
    require(set(read_manifest(mega_b1)).issubset(expected), 'Mega B pass 1 files omitted')
    mega_b2 = ROOT / 'docs/mega_b_pass2_baseline/SHA256SUMS.txt'
    require(sha(mega_b2) == '76eae14e60827ddff6b9977e5fbd65a1805788411a823eb12eb344fc58611fe1', 'Mega B pass 2 predecessor mismatch')
    require(set(read_manifest(mega_b2)).issubset(expected), 'Mega B pass 2 files omitted')
    mega_b3 = ROOT / 'docs/mega_b_pass3_baseline/SHA256SUMS.txt'
    require(sha(mega_b3) == '9760a6f02af373589566b85beb51802a009e4f26e06f2d987c0ddd6786131199', 'Mega B pass 3 predecessor mismatch')
    require(set(read_manifest(mega_b3)).issubset(expected), 'Mega B pass 3 files omitted')
    mega_b4 = ROOT / 'docs/mega_b_pass4_baseline/SHA256SUMS.txt'
    require(sha(mega_b4) == '8215fa968b8dea1e854d5793931d6f865d271d7f4adf6fb16535356bbe7e6842', 'Mega B pass 4 predecessor mismatch')
    require(set(read_manifest(mega_b4)).issubset(expected), 'Mega B pass 4 files omitted')
    mega_b5 = ROOT / 'docs/mega_b_pass5_baseline/SHA256SUMS.txt'
    require(sha(mega_b5) == '541a0cee0b3596497b1741765c93437d8777222011bf953a46dad8ae10beac24', 'Mega B Pass 5 predecessor mismatch')
    require(set(read_manifest(mega_b5)).issubset(expected), 'Mega B Pass 5 files omitted')
    mega_ab_release = ROOT / 'docs/mega_c_pass1_baseline/SHA256SUMS.txt'
    require(sha(mega_ab_release) == 'c8cd2876dfcc9d361daac33325384e57f9a358b109d7295257e2f7cc217fea76', 'Mega A+B publication predecessor mismatch')
    require(set(read_manifest(mega_ab_release)).issubset(expected), 'Mega A+B publication files omitted')
    mega_c1 = ROOT / 'docs/mega_c_pass2_baseline/SHA256SUMS.txt'
    require(sha(mega_c1) == 'e4ba8054237b5a9275f57faa57ce6071c8fc12a11848d4afb2a870e3e967b3d6', 'Mega C Pass 1 predecessor mismatch')
    require(set(read_manifest(mega_c1)).issubset(expected), 'Mega C Pass 1 files omitted')
    mega_c2 = ROOT / 'docs/mega_c_pass3_baseline/SHA256SUMS.txt'
    require(sha(mega_c2) == 'b41e4c8d9924797d3b2d76512c1ab5d7c2479256b4c2a59ed5a80bfbb59ad172', 'Mega C Pass 2 predecessor mismatch')
    require(set(read_manifest(mega_c2)).issubset(expected), 'Mega C Pass 2 files omitted')
    mega_c3 = ROOT / 'docs/mega_c_pass4_baseline/SHA256SUMS.txt'
    require(sha(mega_c3) == '0b4849bcc9c57b36c83a60d65830b614a119857f7b0a69b6cb0b0234602f9ca2', 'Mega C Pass 3 predecessor mismatch')
    require(set(read_manifest(mega_c3)).issubset(expected), 'Mega C Pass 3 files omitted')
    mega_c4 = ROOT / 'docs/mega_c_pass5_baseline/SHA256SUMS.txt'
    require(sha(mega_c4) == '25950068d2413e5e203615280c169702b5c8a7d2c1bb7c64cc5573018eb07a3e', 'Mega C Pass 4 predecessor mismatch')
    require(set(read_manifest(mega_c4)).issubset(expected), 'Mega C Pass 4 files omitted')
    mega_c5 = ROOT / 'docs/mega_c_pass5_integration_baseline/SHA256SUMS.txt'
    require(sha(mega_c5) == '6fee6c247b6a331774691ddf2375a0f1bc69dbf23a3ff75a25613342ac405f0a', 'Mega C Pass 5 predecessor mismatch')
    require(set(read_manifest(mega_c5)).issubset(expected), 'Mega C Pass 5 files omitted')
    c83 = ROOT / 'docs/c83_native_verified_baseline/SHA256SUMS.txt'
    require(sha(c83) == '498d59117269360a8b4fb7333724d01f7ec67ca8686174996f92af0a4ebd875a', 'C83 native predecessor mismatch')
    require(set(read_manifest(c83)).issubset(expected), 'C83 native files omitted')
    d84_base = ROOT / 'docs/mega_d_pass1_baseline/SHA256SUMS.txt'
    require(sha(d84_base) == '637483ccc22ceaea06cc0fe7b5c76c6c166167382bf37dfb3383d294c85a8007', 'D84 verified publication predecessor mismatch')
    require(set(read_manifest(d84_base)).issubset(expected), 'D84 publication predecessor files omitted')
    d86_base = ROOT / 'docs/mega_d_pass3_baseline/SHA256SUMS.txt'
    require(sha(d86_base) == '9ec4805ffb74ad311c91c2f435406fd5bd270874ce20aee3325353ffeb146769', 'D86 predecessor mismatch')
    require(set(read_manifest(d86_base)).issubset(expected), 'D86 files omitted')
    d87 = ROOT / 'docs/mega_d_pass4_baseline/SHA256SUMS.txt'
    require(sha(d87) == 'c56fcd54898db61f63548305891f6365b8fb02938e07cf4ee715ae1b375e35f7', 'D87 predecessor mismatch')
    require(set(read_manifest(d87)).issubset(expected), 'D87 files omitted')
    d88 = ROOT / 'docs/mega_d_pass5_baseline/SHA256SUMS.txt'
    require(sha(d88) == '6fbe223f6d016078b7f627ae2ad82866e5d7278874a6aa6d362085095f4202de', 'D88 predecessor mismatch')
    require(set(read_manifest(d88)).issubset(expected), 'D88 files omitted')
    d89 = ROOT / 'docs/mega_d_pass6_baseline/SHA256SUMS.txt'
    require(sha(d89) == 'b2757b20ef1e6bcaf4aa052542eb816a3c9c22f224d884ec5e81d839c6974b66', 'D89 predecessor mismatch')
    require(set(read_manifest(d89)).issubset(expected), 'D89 files omitted')
    d90 = ROOT / 'docs/d90_native_verified_baseline/SHA256SUMS.txt'
    require(sha(d90) == '1228d8ba2e2cc50974c52a82cc8d5e751d78cd9e410986a36984134cebfd5b22', 'D90 native predecessor mismatch')
    require(set(read_manifest(d90)).issubset(expected), 'D90 native files omitted')
    require(not set(MANIFESTS).intersection(expected), 'manifest self reference')
    for name, value in expected.items():
        path = ROOT / name
        require(path.is_file() and sha(path) == value, 'Sprint65 package file mismatch: '+name)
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
    print(f'PASS: Sprint65 package {len(expected)-2} tracked hashes plus both manifests; manifest SHA256 {digest}')

if __name__ == '__main__':
    main()
