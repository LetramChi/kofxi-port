import importlib.util
from pathlib import Path
import subprocess
import unittest

SPEC = importlib.util.spec_from_file_location(
    'a029_composition', Path(__file__).resolve().parents[1] / 'scripts/kofxi/verify_a029_snapshot_composition.py')
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class CompositionResultTests(unittest.TestCase):
    output = ('RESULT A029_CAPTURE actor=8c197594 cursor=00000000 original_r0=00000000 '
              'lifted_r0=00000000 memory_mismatches=0 original_accesses=488 lifted_accesses=488\n'
              'RESULT A029_BRIDGES leaf_original=0 pair_original=0 distinct=6\n')

    def evaluate(self, output=None, returncode=0, actor=0x8c197594):
        return MODULE.evaluate_run(actor, subprocess.CompletedProcess(
            [], returncode, self.output if output is None else output, ''))['passed']

    def test_complete_result(self):
        self.assertTrue(self.evaluate())

    def test_missing_and_duplicate_summaries(self):
        for output in ('', self.output.splitlines()[0], self.output * 2):
            self.assertFalse(self.evaluate(output))

    def test_every_acceptance_field_and_process_exit(self):
        for before, after in [('leaf_original=0', 'leaf_original=1'),
                              ('pair_original=0', 'pair_original=1'),
                              ('memory_mismatches=0', 'memory_mismatches=1'),
                              ('lifted_r0=00000000', 'lifted_r0=00000001'),
                              ('lifted_accesses=488', 'lifted_accesses=487'),
                              ('cursor=00000000', 'cursor=00000001')]:
            with self.subTest(field=before):
                self.assertFalse(self.evaluate(self.output.replace(before, after)))
        self.assertFalse(self.evaluate(returncode=1))
        self.assertFalse(self.evaluate(actor=0x8c198398))
        self.assertFalse(self.evaluate(self.output.replace('488', '0')))


if __name__ == '__main__':
    unittest.main()
