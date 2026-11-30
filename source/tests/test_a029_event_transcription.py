import importlib.util
from pathlib import Path
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location('event_transcription', ROOT / 'scripts/kofxi/transcribe_event_dispatch.py')
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)
AUDIT_SPEC = importlib.util.spec_from_file_location('event_audit', ROOT / 'scripts/kofxi/audit_event_dispatch_regs.py')
AUDIT = importlib.util.module_from_spec(AUDIT_SPEC)
AUDIT_SPEC.loader.exec_module(AUDIT)


class EventTranscriptionTests(unittest.TestCase):
    def test_changed_reference_is_rejected_before_conversion(self):
        with self.assertRaises(ValueError):
            MODULE.transcribe(b'not the inspected emitted source')

    def test_nested_arguments_preserved(self):
        seen = []
        result = MODULE.rewrite_calls('f(a, (b+c), g(d,e));', 'f',
                                      lambda args: seen.append(args) or 'replaced()')
        self.assertEqual(seen, [['a', '(b+c)', 'g(d,e)']])
        self.assertEqual(result, 'replaced();')

    def test_static_memory_schema_order_and_PC(self):
        reference = 'm.write16_at(0x8c000010u, a, v); m.read32_fast(b); read_pair(m,c);'
        candidate = ('memory->write(memory->context,0x8c000010u,a,v,16u); '
                     'memory->read_fast(memory->context,b,32u); event_read_pair(memory,c);')
        self.assertEqual(AUDIT.sites(reference, False), AUDIT.sites(candidate, True))
        self.assertNotEqual(AUDIT.sites(reference, False), AUDIT.sites(candidate.replace('16u', '8u'), True))
        self.assertNotEqual(AUDIT.sites(reference, False), AUDIT.sites(candidate.replace('000010', '000012'), True))

    def test_FR_assignment_does_not_rewrite_equality(self):
        returned = ('        const std::uint32_t rts_target = c.pr;\n'
                    '        if (!resume_pc && rts_target != entry_pr) nonlocal_return(c, m, rts_target);\n'
                    '        return;\n')
        body = ('L_8c0a2060:\n    c.fr[0] = c.fr[3];\n    c.t = c.fr[0] == c.fr[3];\n' + returned*26 +
                'call_guest_direct(c, m, 0x8c0a0a84u, &fn_8c0a0a84);\n'*65 +
                'call_guest_indirect(c, m, target);\n'
                'if (c.cycles >= c.next_event) { c.pc = 0x8c0a2578u; deliver_irq(c, m); }\n}')
        fake_digest = type('Digest', (), {'hexdigest': lambda _: MODULE.SOURCE_SHA})()
        with patch.object(MODULE, 'body_for', return_value=body), patch.object(MODULE.hashlib, 'sha256', return_value=fake_digest):
            converted = MODULE.transcribe(b'test-only mock reference')
        self.assertIn('event_set_fr(fpu, 0, event_fr(fpu, 3));', converted)
        self.assertIn('regs->t = event_fr(fpu, 0) == event_fr(fpu, 3);', converted)


if __name__ == '__main__':
    unittest.main()
