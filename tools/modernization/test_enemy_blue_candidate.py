"""A shared file must update every qualified owner without merging shadow semantics."""
import copy
import unittest
from prepare_enemy_blue_candidate import replacement_for_descriptor


class SharedOwnerTests(unittest.TestCase):
    def setUp(self):
        self.body = dict(id='body', file='body.rgba', sha256='old', width=16, height=14,
                         density=12, ground_shadow=dict(owner_type=5))
        self.alias = {**self.body, 'id': 'owner36-body', 'ground_shadow': dict(owner_type=36)}
        self.replacements = {'body': dict(original_id='body', sha256='blue')}

    def resolve(self, alias, active=None):
        return replacement_for_descriptor(alias, {'body': self.body}, self.replacements,
                                          active if active is not None else {'owner36-body'})

    def test_exact_shared_body_preserves_owners(self):
        before = copy.deepcopy(self.alias)
        self.assertEqual(self.resolve(self.alias)['sha256'], 'blue')
        self.assertEqual(self.alias, before)
        self.assertEqual(self.body['ground_shadow']['owner_type'], 5)

    def test_nonidentical_shared_bytes_or_geometry_rejected(self):
        for field in ('file', 'sha256', 'width', 'height', 'density'):
            broken = {**self.alias, field: 'different'}
            with self.assertRaises(AssertionError): self.resolve(broken)

    def test_inactive_or_wrong_owner_rejected(self):
        with self.assertRaises(AssertionError): self.resolve(self.alias, set())
        with self.assertRaises(AssertionError):
            self.resolve({**self.alias, 'ground_shadow': dict(owner_type=5)})


if __name__ == '__main__':
    unittest.main()
