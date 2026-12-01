#!/usr/bin/env python3
"""Verify baseline ISA and the separately dispatched AVX-512F gate."""
from collections import Counter
import json
import re
import subprocess
import sys
from pathlib import Path


GATE_SYMBOL = re.compile(r"^dpdfnet[28]_private_gates_avx512f(?:\.cold)?$")

PAIR_SYMBOL = re.compile(r"^dpdfnet[28]_private_qaffine4pair64_packed512$")
CONV_EVEX = {"vbroadcastss", "vfmadd231ps", "vmovaps", "vmovups", "vmovdqa64", "vmovdqu64"}
PAIR_EVEX = {"vpxord": 8, "vmovdqu64": 16, "vpbroadcastd": 64,
             "vpdpbusd": 64, "vpaddd": 4, "vextracti64x4": 4}
GATE_EVEX = {
    "vaddps", "vbroadcastss", "vcvttps2dq", "vdivps", "vfmadd132ps", "vfmadd213ps",
    "vfmadd231ps", "vfnmadd132ps", "vfnmadd213ps", "vfnmadd231ps", "vmaxps",
    "vminps", "vmovaps", "vmovdqa32", "vmovdqa64", "vmovdqu32", "vmovdqu64",
    "vmovups", "vmulps", "vpaddd", "vpandd", "vpandnd", "vpslld", "vpsrld",
    "vpternlogd", "vpxord", "vrndscaleps", "vscalefps", "vsubps",
}


def inspect_disassembly(output, path, gate_opcodes=None, pair_opcodes=None):
    """Inspect the opcode after optional prefixes inserted by GNU branch padding."""
    vnni = 0
    symbol = ""
    prefixes = {0xf0, 0xf2, 0xf3, 0x2e, 0x36, 0x3e, 0x26, 0x64, 0x65, 0x66, 0x67}
    for line in output.splitlines():
        heading = re.match(r'^\s*[0-9a-f]+ <([^>]+)>:$', line)
        if heading:
            symbol = heading[1]
        match = re.match(r'^\s*[0-9a-f]+:\s+((?:[0-9a-f]{2}\s+)+)(.*)$', line)
        if not match:
            continue
        encoding = [int(value, 16) for value in match[1].split()]
        index = 0
        while index < len(encoding) and (encoding[index] in prefixes or 0x40 <= encoding[index] <= 0x4f):
            index += 1
        if index == len(encoding):
            continue
        # Opmask instructions such as KMOVW/KORTESTW use VEX, despite
        # requiring AVX-512. EVEX-byte rejection alone cannot protect AVX2.
        tokens = match[2].split()
        text_prefixes = {'cs', 'ds', 'es', 'ss', 'fs', 'gs', 'data16', 'addr32',
                         'lock', 'rep', 'repz', 'repnz', 'bnd', '{vex}', '{evex}'}
        while tokens and tokens[0] in text_prefixes:
            tokens.pop(0)
        if (Path(path).name == "depthwise_shared_avx512f.c.o"
                and re.fullmatch(r"(?:dpdfnet[28]_private_depthwise_taps_wide|wide[23])(?:\..*)?", symbol)
                and tokens):
            if tokens[0] == "kmovw" and re.search(r'%k[0-7]\b', match[2]):
                continue
            # These scalar EVEX forms use AVX512F high XMM registers.
            if (encoding[index] == 0x62 and tokens[0] in
                    {"vinsertps", "vmovd", "vmovq", "vmovsd", "vmovss"}
                    and re.search(r'%xmm[0-9]+\b', match[2])
                    and not re.search(r'%[yz]mm[0-9]+\b', match[2])):
                continue
            if (encoding[index] == 0x62 and tokens[0] in {
                "vaddps", "vbroadcastss", "vmovaps", "vmovdqa32", "vmovdqa64",
                "vmovdqu32", "vmovdqu64", "vmovups", "vmulps", "vpermps",
                "vpermi2ps", "vpermt2ps", "vpxord", "vxorps",
            } and re.search(r'%zmm[0-9]+\b', match[2])):
                continue
        # Separate objects and symbols keep EVEX confined to the dispatched leaf.
        if encoding[index] == 0x62:
            if (Path(path).name == "qaffine256_stripe_evex.S.o"
                    and symbol == "dpdfnet2_private_qaffine256_stripe_evex"
                    and tokens and tokens[0] in {
                        "vbroadcastss", "vpbroadcastd", "vpxord", "vpdpbusd",
                        "vpaddd", "vpmulld", "vcvtdq2ps", "vmulps", "vfmadd213ps", "vmovups",
                    } and re.search(r'%zmm[0-9]+\b', match[2]) and '%k' not in match[2]):
                continue

            if (Path(path).name == "df_temporal_avx512f.c.o"
                    and re.fullmatch(r"dpdfnet[28]_private_df_temporal_avx512f(?:\..*)?", symbol)
                    and tokens and tokens[0] in {
                        "vbroadcastss", "vfmadd132ps", "vfmadd213ps", "vfmadd231ps",
                        "vmovaps", "vmovups", "vmovdqa64", "vmovdqu64", "vxorps", "vpxord",
                    }
                    and re.search(r'%zmm[0-9]+\b', match[2])
                    and '%k' not in match[2]):
                continue


            if (Path(path).name == "conv3_avx512f.c.o"
                    and re.fullmatch(r"(?:dpdfnet[28]_private_conv3_avx512f|dense|depthwise)(?:\..*)?", symbol)
                    and tokens and tokens[0] in CONV_EVEX and re.search(r'%zmm[0-9]+\b', match[2])
                    and '%k' not in match[2]):
                continue

            if (pair_opcodes is not None and PAIR_SYMBOL.fullmatch(symbol)
                    and tokens and tokens[0] in PAIR_EVEX
                    and re.search(r'%zmm[0-9]+\b', match[2]) and '{%k' not in match[2]):
                pair_opcodes[tokens[0]] += 1
                continue
            if (gate_opcodes is None or not GATE_SYMBOL.fullmatch(symbol)
                    or not tokens or tokens[0] not in GATE_EVEX
                    or not re.search(r'%zmm[0-9]+\b', match[2])):
                raise SystemExit(f'Unexpected EVEX instruction in {path}: {line.strip()}')
            gate_opcodes.add(tokens[0])
            continue
        if (tokens and tokens[0].startswith('k')) or re.search(r'%k[0-7]\b', match[2]):
            raise SystemExit(f'Unexpected opmask instruction in {path}: {line.strip()}')
        if re.search(r'\bvpdpbusd\b', match[2]):
            if encoding[index] != 0xc4:
                raise SystemExit(f'Expected VEX VPDPBUSD in {path}: {line.strip()}')
            vnni += 1
    return vnni


def main():
    if len(sys.argv) < 3:
        raise SystemExit('Usage: vnni_isa_contract.py objdump object...')
    arguments = sys.argv[2:]
    match_gates = "--avx512f-gates" in arguments
    match_pair = "--wide-pair" in arguments
    require_vnni = "--no-vnni" not in arguments
    objects = [argument for argument in arguments if argument not in {"--avx512f-gates", "--no-vnni", "--wide-pair"}]
    vnni, gate_objects, pair_objects = 0, 0, 0
    for name in objects:
        path = Path(name)
        output = subprocess.check_output([sys.argv[1], '-d', '-w', '--', str(path)], text=True)
        gate_opcodes = set() if match_gates and path.name == "gates_avx512f.c.o" else None
        pair_opcodes = Counter() if match_pair and path.name == "dpdf_qaffine4pair64_packed512.S.o" else None
        vnni += inspect_disassembly(output, path, gate_opcodes, pair_opcodes)
        if pair_opcodes is not None:
            if pair_opcodes != PAIR_EVEX:
                raise SystemExit(f'Unexpected wide-pair instruction counts in {path}: {pair_opcodes}')
            pair_objects += 1
        if gate_opcodes is not None:
            if not {"vdivps", "vrndscaleps"} <= gate_opcodes:
                raise SystemExit(f'Missing wide exact gate instructions in {path}')
            model2 = "dpdfnet2_private_gates_avx512f>:" in output
            model8 = "dpdfnet8_private_gates_avx512f>:" in output
            if model2 == model8 or ("vscalefps" in gate_opcodes) != model2:
                raise SystemExit(f'Incorrect model-specific exponent scaling in {path}')
            gate_objects += 1
    if bool(vnni) != require_vnni:
        raise SystemExit(f'Unexpected number of VEX VPDPBUSD sites: {vnni}')
    if match_gates and gate_objects != 2:
        raise SystemExit(f'Expected two separately dispatched wide gate objects, found {gate_objects}')

    if match_pair and pair_objects != 2:
        raise SystemExit(f'Expected two separately dispatched wide pair objects, found {pair_objects}')
    print(json.dumps({'objects': len(objects), 'vex_dot_sites': vnni,
                      'evex_gate_objects': gate_objects, 'evex_pair_objects': pair_objects, 'avx512_required_for_baseline': False}))


if __name__ == '__main__':
    main()
