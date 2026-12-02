import importlib.util
from pathlib import Path
import subprocess
import unittest

SPEC = importlib.util.spec_from_file_location('resource_dispatch', Path(__file__).resolve().parents[1] /
                                             'scripts/kofxi/verify_a029_resource_dispatch.py')
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class ResourceDispatchTests(unittest.TestCase):
    def output(self):
        return ''.join(f'A029_RESOURCE_CAPTURE_PASS actor={a:08x} selector=0100 result=8c19150c directed_call=1\n'
                       'A029_RESOURCE_C_CONTRACT root=8c0c6338 handler_direct_original_bridges=0\n'
                       for a in sorted(MODULE.ACTORS))

    def evaluate(self, text=None, code=0):
        return MODULE.evaluate(0x100, subprocess.CompletedProcess([], code,
                               self.output() if text is None else text, ''))['passed']

    def test_exact_actor_set(self):
        self.assertTrue(self.evaluate())
        self.assertFalse(self.evaluate(self.output().replace('8c197594', '8c198398')))

    def test_missing_duplicate_and_wrong_selector(self):
        self.assertFalse(self.evaluate(''))
        self.assertFalse(self.evaluate(self.output() * 2))
        self.assertFalse(self.evaluate(self.output().replace('selector=0100', 'selector=0101')))

    def test_process_must_succeed(self):
        self.assertFalse(self.evaluate(code=1))

    def test_original_handler_bridge_and_wrong_root_rejected(self):
        self.assertFalse(self.evaluate(self.output().replace('bridges=0', 'bridges=1')))
        self.assertFalse(self.evaluate(self.output().replace('root=8c0c6338', 'root=8c0c3b34')))
        self.assertFalse(self.evaluate(self.output().replace(
            'A029_RESOURCE_C_CONTRACT root=8c0c6338 handler_direct_original_bridges=0\n', '')))

    def test_known_original_handler_is_not_reported_as_retired(self):
        output = self.output().replace('selector=0100', 'selector=003a').replace('bridges=0', 'bridges=1')
        process = subprocess.CompletedProcess([], 0, output, '')
        self.assertTrue(MODULE.evaluate(0x3a, process)['passed'])
        process.stdout = output.replace('bridges=1', 'bridges=0')
        self.assertFalse(MODULE.evaluate(0x3a, process)['passed'])


if __name__ == '__main__':
    unittest.main()
