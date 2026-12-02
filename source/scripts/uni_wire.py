#!/usr/bin/env python3
"""Wire transcribed bodies into the tree: body in uni.c, prototype in uni.h, verifier dispatch.

For each address this runs scripts/uni_transcode.py, appends the body to decomp/kofxi/src/uni.c,
adds the prototype to decomp/kofxi/include/uni.h and a `run_transcribed` branch to the
state-driver mode of recomp/tools/verify_uni_scene_transition.cpp, then prints the entry store
PC the probe must arm to snapshot that function.

    python3 scripts/uni_wire.py 0x8C076EAC 0x8C076EDE

Re-running for an address that is already wired replaces its body, which is how a change in the
transcriber is propagated to bodies that were emitted before it.
"""

import argparse
import re
import subprocess
import sys
from pathlib import Path

UNI_C = Path('decomp/kofxi/src/uni.c')
UNI_H = Path('decomp/kofxi/include/uni.h')
VERIFIER = Path('recomp/tools/verify_uni_scene_transition.cpp')


def head_words(lines):
    """First lines of the transcribed body, for the prototype comment."""
    for line in lines:
        if line.startswith('uint32_t '):
            return line.strip()
    return ''


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('addresses', nargs='+')
    parser.add_argument('--note', default='', help='tracker note for every body in this run')
    arguments = parser.parse_args()

    header = UNI_H.read_text()
    source = UNI_C.read_text()
    verifier = VERIFIER.read_text()
    added = []
    for text in arguments.addresses:
        address = int(text, 16)
        name = 'uni_%x' % address
        generated = subprocess.run([sys.executable, 'scripts/uni_transcode.py', hex(address)],
                                   capture_output=True, text=True)
        if generated.returncode != 0:
            print('%s: transcriber refused: %s' % (hex(address), generated.stderr.strip().split('\n')[-1]))
            continue
        body = generated.stdout
        marker = '/* 0x%X: transcribed' % address
        if marker in source:
            start = source.index(marker)
            # a body ends with a brace in column zero, whether or not the file ends with a newline
            closing = re.compile(r'^}\s*$', re.M).search(source, start)
            if not closing:
                raise SystemExit('no closing brace for the existing body of 0x%X' % address)
            if body.endswith('}\n') and source[closing.end():closing.end() + 1] != '\n':
                body += '\n'
            source = source[:start] + body + source[closing.end() + 1:]
        else:
            source = source.rstrip('\n') + '\n\n' + body
        prototype = ('/* 0x%X: transcribed from the generated unit by scripts/uni_transcode.py.%s */\n'
                     'uint32_t %s(UniSec4Regs *regs, const UniSec4Calls *calls);\n'
                     % (address, (' ' + arguments.note) if arguments.note else '', name))
        if ('uint32_t %s(UniSec4Regs' % name) in header:
            header = re.sub(r'/\* 0x%X: transcribed[^*]*\*/\nuint32_t %s\(UniSec4Regs \*regs, const UniSec4Calls \*calls\);\n'
                            % (address, name), prototype, header)
        else:
            anchor = '#endif'
            header = header.replace(anchor, prototype + anchor, 1)
        branch = '  if(pc==0x%Xu)return run_transcribed(%s,r4,r5,r6,r7,calls);' % (address, name)
        if branch not in verifier:
            anchor = '  throw std::runtime_error("state-driver: no C body for that pc");'
            verifier = verifier.replace(anchor, branch + '\n' + anchor, 1)
        added.append(address)

    UNI_H.write_text(header)
    UNI_C.write_text(source)
    VERIFIER.write_text(verifier)

    # the probe triggers on the first store of a function, so that PC is its entry snapshot
    from importlib.util import module_from_spec, spec_from_file_location
    spec = spec_from_file_location('ut', 'scripts/uni_transcode.py')
    transcriber = module_from_spec(spec)
    spec.loader.exec_module(transcriber)
    text = transcriber.read_sources('.')
    for address in added:
        body = '\n'.join(transcriber.extract_body(text, address))
        stores = re.findall(r'm\.write\d+_at\((0x[0-9a-f]+)u', body)
        print('0x%X wired; arm KOFXI_UNI_ENTRY_SNAPSHOT_PC=%s (first store)' % (address, stores[0] if stores else '-'))


if __name__ == '__main__':
    main()
