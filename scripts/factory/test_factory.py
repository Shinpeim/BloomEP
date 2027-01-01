import json
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import factory
import github as gh
import pipeline
import quota
import workers


def issue(**changes):
    return dict(dict(number=42, user=dict(id=gh.OWNER), labels=[], state='open',
                     title='test', body='example'), **changes)


class Controls(unittest.TestCase):
    def test_identity(self):
        self.assertTrue(gh.eligible(issue()))
        for data in [dict(user=dict(id=1)), dict(number=16), dict(pull_request={}),
                     dict(state='closed'), dict(labels=[dict(name='idea')]),
                     dict(labels=[dict(name='verification')])]:
            self.assertFalse(gh.eligible(issue(**data)))

    def test_quota(self):
        window = dict(windowDurationMins=10080, resetsAt=300, usedPercent=40)
        for key in ['primary', 'secondary']:
            self.assertEqual(quota.remaining({key: window}, 10), 60)
        for bad in [dict(resetsAt=5), dict(windowDurationMins=300), dict(usedPercent=-1)]:
            self.assertIsNone(quota.remaining(dict(primary=dict(window, **bad)), 10))
        for value in [None, 0, 29]:
            with patch.object(quota, 'read', return_value=value), self.assertRaises(workers.Paused):
                pipeline.budget()

    def test_limits(self):
        v = dict(retries=0)
        for _ in range(2):
            pipeline.retry(v, 'fix')
        with self.assertRaises(RuntimeError):
            pipeline.retry(v, 'again')
        with self.assertRaises(TimeoutError):
            pipeline.Pipeline(dict(number=42, seconds=3601), None).ttl()

    def test_comments(self):
        rows = [issue(id=i, body=body, created_at='now') for i, body in enumerate(
            ['ordinary', 'prefix /fix x', '/fixme x', '/fix valid', 'ok\n/fix second'])]
        rows.append(issue(id=5, body='/fix bad', user=dict(id=1)))
        with patch.object(gh, 'pages', side_effect=[rows, [], []]):
            self.assertEqual(gh.commands(7, ['issue:3']), [('now', 'issue:4', 'second')])

    def test_ci(self):
        run = dict(id=99, app=dict(slug='github-actions'), name='test', conclusion='success')
        mac = dict(run, name='macOS plugins')
        with patch.object(gh, 'api', return_value=dict(check_runs=[run])):
            self.assertEqual(gh.checks('sha'), 'waiting')
        with patch.object(gh, 'api', return_value=dict(check_runs=[run, mac])):
            self.assertEqual(gh.checks('sha'), 'passed')
        mac['conclusion'] = 'failure'
        with patch.object(gh, 'api', side_effect=[dict(check_runs=[run, mac]),
                                                dict(steps=[dict(name='auval', conclusion='failure')])]):
            self.assertIn('auval', gh.checks('sha'))

    def test_question(self):
        job = factory.new_job(issue(), 90, 'day')
        job.update(status='question', question=10)
        with patch.object(gh, 'pages', return_value=[issue(id=9), issue(id=11, user=dict(id=2)),
                                                     issue(id=12, body='owner reply')]):
            factory.reconcile(job, issue())
        self.assertEqual(job['status'], 'ready')
        self.assertTrue(job['request'].endswith('owner reply'))


class Integration(unittest.TestCase):
    """Real git worktrees and local pushes. Fake GitHub, Codex and audio."""
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        self.home = root / 'state'
        self.home.mkdir()
        self.repo = root / 'repo'
        self.repo.mkdir()
        remote = root / 'origin.git'
        self.git('init', '-q', '-b', 'main')
        self.git('config', 'user.name', 'Test')
        self.git('config', 'user.email', 'test@example.invalid')
        self.git('config', 'commit.gpgsign', 'false')
        (self.repo / 'Makefile').write_text('test:\n\t@echo passed\ndemo:\n\tmkdir -p out\n'
                                           '\tcp Engine.h out/BloomEP-Motion.wav\n')
        (self.repo / 'Engine.h').write_text('base\n')
        (self.repo / '.gitignore').write_text('/out/\n')
        self.git('add', '.')
        self.git('commit', '-qm', 'base')
        self.git('init', '--bare', '-q', str(remote))
        self.git('remote', 'add', 'origin', str(remote))
        self.git('push', '-q', 'origin', 'main')
        self.prs = {}
        self.comments = {}
        self.calls = []
        self.left = 90
        self.plans = ['one', 'two']
        self.mock(factory, 'HOME', new=self.home)
        self.mock(pipeline, 'HOME', new=self.home)
        self.mock(pipeline, 'ROOT', new=self.repo)
        self.mock(pipeline.Pipeline, 'build', new=lambda obj, cwd, target:
                  obj.command(cwd, 'make', '-B', target))
        self.mock(factory, 'preflight')
        self.mock(quota, 'read', side_effect=lambda: self.left)
        self.mock(workers, 'run', side_effect=self.worker)
        self.mock(gh, 'api', side_effect=self.api)
        self.mock(gh, 'pages', side_effect=lambda p: [issue()] if p.startswith('/issues?')
                  else self.comments.get(p, []))
        self.mock(gh, 'checks', return_value='passed')
        self.mock(gh, 'comment', return_value=dict(id=500))

    def mock(self, obj, name, **kwargs):
        mock = patch.object(obj, name, **kwargs)
        self.addCleanup(mock.stop)
        return mock.start()

    def git(self, *args):
        return subprocess.check_output(['git', *args], cwd=self.repo, text=True).strip()

    def api(self, path, **data):
        if path == '/issues/42':
            return issue()
        if path == '/pulls':
            number = len(self.prs) + 100
            self.assertTrue(data['draft'])
            self.prs[number] = issue(number=number, merged=False, base=dict(ref='main'),
                                     head=dict(ref=data['head'], repo=dict(full_name=gh.REPO)))
        else:
            number = int(path.split('/')[-1])
        pr = self.prs[number]
        if 'state' in data:
            pr['state'] = data['state']
        pr['head']['sha'] = self.git('rev-parse', 'origin/' + pr['head']['ref'])
        return pr

    def worker(self, role, cwd, deadline, data):
        self.calls.append(role)
        if role == 'Developer':
            with (cwd / 'Engine.h').open('a') as f:
                print(data['plan'], data['feedback'], 'done', file=f)
            return dict(summary='ok')
        if role == 'Planner':
            return dict(requirements='requirements')
        if role == 'Coordinator':
            return dict(question='', plans=self.plans, dsp=True)
        return dict(defects='')

    def poll(self):
        factory.Factory().poll()
        return json.loads((self.home / 'jobs.json').read_text())['42']

    def test_ci_retry_limit(self):
        self.plans = ['one']
        gh.checks.return_value = 'CI failure'
        self.poll()
        self.poll()
        self.poll()
        job = self.poll()
        self.assertEqual(job['status'], 'blocked')
        self.assertEqual(job['variants'][0]['retries'], 2)
        self.assertEqual(self.calls.count('Developer'), 3)

    def test_daily_limit(self):
        daemon = factory.Factory()
        day = factory.datetime.date.today().isoformat()
        daemon.jobs = {str(i): dict(day=day, status='done') for i in range(3)}
        daemon.poll()
        self.assertEqual(self.calls, [])
        quota.read.assert_not_called()

    def test_no_quota(self):
        self.left = None
        with self.assertRaises(workers.Paused):
            factory.Factory().poll()
        self.assertFalse((self.home / 'jobs.json').exists())
        self.assertEqual(self.calls, [])

    def test_experiment(self):
        job = self.poll()
        self.assertEqual(job['status'], 'watch')
        folder = self.home / '42'
        self.assertEqual((folder / 'base.wav').read_text(), 'base\n')
        first = (folder / '1.wav').read_text()
        self.assertIn('one', first)
        self.comments['/pulls/101/reviews'] = [issue(id=10, body='/fix softer', submitted_at='now')]
        self.poll()
        self.poll()
        self.assertEqual(self.calls.count('Developer'), 3)
        self.assertEqual(len(self.prs), 2)
        self.assertEqual((folder / '1.wav').read_text(), first)
        self.assertIn('softer', (folder / '2.wav').read_text())
        self.prs[101].update(merged=True, state='closed')
        self.assertEqual(self.poll()['winner'], 101)
        self.assertEqual(self.prs[100]['state'], 'closed')

    def test_low_budget_single_and_restart(self):
        self.left = 35
        self.assertEqual(len(self.poll()['variants']), 1)
        self.poll()
        self.assertEqual(self.calls.count('Developer'), 1)
        self.comments['/issues/100/comments'] = [issue(id=20, body='/fix again', created_at='now')]
        self.poll()
        self.assertEqual(self.calls.count('Developer'), 2)
        self.assertEqual(len(self.prs), 1)
        daemon = factory.Factory()
        daemon.jobs['42']['status'] = 'running'
        daemon.save()
        self.assertEqual(self.poll()['status'], 'blocked')
        self.assertEqual(self.calls.count('Developer'), 2)


if __name__ == '__main__':
    unittest.main()
