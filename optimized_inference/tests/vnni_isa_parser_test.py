"""Regression cases for padded VEX and concealed EVEX encodings."""
import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location('isa', Path(__file__).with_name('vnni_isa_contract.py'))
isa = importlib.util.module_from_spec(spec)
spec.loader.exec_module(isa)


class OpcodeContracts(unittest.TestCase):
    def test_plain_vex_dot(self):
        self.assertEqual(isa.inspect_disassembly(' 152: c4 e2 7d 50 08 vpdpbusd (%rax),%ymm0,%ymm1', 'plain'), 1)

    def test_actual_gnu_branch_padding(self):
        self.assertEqual(isa.inspect_disassembly(' 152: 2e 2e c4 e2 7d 50 08 cs cs {vex} vpdpbusd (%rax),%ymm0,%ymm1', 'padded'), 1)

    def test_plain_evex_is_rejected(self):
        with self.assertRaisesRegex(SystemExit, 'Unexpected EVEX'):
            isa.inspect_disassembly(' 100: 62 f2 7d 28 50 08 vpdpbusd (%rax),%ymm0,%ymm1', 'evex')

    def test_prefixes_cannot_hide_evex(self):
        with self.assertRaisesRegex(SystemExit, 'Unexpected EVEX'):
            isa.inspect_disassembly(' 100: 2e 2e 62 f2 7d 28 50 08 cs cs vpdpbusd (%rax),%ymm0,%ymm1', 'padded-evex')

    def test_wide_gate_is_restricted_to_its_symbol_and_instruction_family(self):
        division = ' 100: 62 f1 74 48 5e d0 vdivps %zmm0,%zmm1,%zmm2'
        bit_count = ' 106: 62 f2 7d 48 55 c0 vpopcntd %zmm0,%zmm0'
        wide = '00000100 <dpdfnet2_private_gates_avx512f>:\n'
        opcodes = set()
        self.assertEqual(isa.inspect_disassembly(wide + division, 'gate', opcodes), 0)
        self.assertEqual(opcodes, {'vdivps'})
        for code in (division, wide + bit_count, wide + division.replace('zmm', 'ymm')):
            with self.subTest(code=code), self.assertRaisesRegex(SystemExit, 'Unexpected EVEX'):
                isa.inspect_disassembly(code, 'gate', set())

    def test_vex_opmask_is_rejected(self):
        for instruction in (' 100: c5 f8 98 c0 kortestw %k0,%k0',
                            ' 100: c5 f8 92 f8 kmovw %eax,%k7',
                            ' 100: 2e c5 f8 92 f8 cs kmovw %eax,%k7'):
            with self.subTest(instruction=instruction), self.assertRaisesRegex(SystemExit, 'Unexpected opmask'):
                isa.inspect_disassembly(instruction, 'vex-mask')

    def test_displacement_byte_is_not_opcode(self):
        self.assertEqual(isa.inspect_disassembly(' 100: 48 8b 40 62 mov 0x62(%rax),%rax', 'displacement'), 0)

    def test_dot_mnemonic_requires_vex_encoding(self):
        with self.assertRaisesRegex(SystemExit, 'Expected VEX'):
            isa.inspect_disassembly(' 100: 0f 38 50 08 vpdpbusd (%rax),%ymm0,%ymm1', 'bad-dot')


if __name__ == '__main__':
    unittest.main()
