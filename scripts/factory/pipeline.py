"""One issue at a time, with independent worktrees and a shared base."""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import shutil
import subprocess
import time

import github as gh
import quota
import workers
from workers import HOME, ROOT, Paused


def budget():
    left = quota.read()
    if left is None or left < 30:
        raise Paused('weekly quota')
    return left


def retry(variant, feedback):
    if variant['retries'] >= 2:
        raise RuntimeError('repair limit')
    variant.update(retries=variant['retries'] + 1, feedback=feedback, phase='develop')


class Pipeline:
    def __init__(self, job, save):
        self.job = job
        self.save = save
        self.folder = HOME / str(job['number'])
        self.deadline = time.time() + 3600 - job['seconds']

    def ttl(self):
        seconds = self.deadline - time.time()
        if seconds <= 0:
            raise TimeoutError('issue time limit')
        return seconds

    def command(self, cwd, *args):
        return subprocess.check_output(args, cwd=cwd, timeout=self.ttl(),
                                       stderr=subprocess.STDOUT, text=True).strip()

    def build(self, cwd, target):
        args = ['codex', 'sandbox', '-c', 'sandbox_mode="workspace-write"',
                '-c', 'sandbox_workspace_write.network_access=false', '--', 'make', '-B', target]
        env = quota.CODEX_ENV.copy()
        sdk = Path('/Applications/Xcode.app/Contents/Developer/Platforms/MacOSX.platform/Developer/SDKs/MacOSX.sdk')
        if sdk.is_dir():
            env['SDKROOT'] = str(sdk)
        with subprocess.Popen(args, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                              env=env, text=True, start_new_session=True) as proc:
            try:
                output, _ = proc.communicate(timeout=self.ttl())
            finally:
                if proc.poll() is None:
                    os.killpg(proc.pid, 9)
            if proc.returncode:
                raise subprocess.CalledProcessError(proc.returncode, args, output)
            return output

    def agent(self, role, cwd, **data):
        left = budget()
        if data.get('index', 1) > 1 and left < 50:
            raise Paused('single variant only')
        self.ttl()
        return workers.run(role, cwd, self.deadline, dict(issue=self.job['request'],
                           BASE=self.job['base'], requirements=self.job.get('requirements'), **data))

    def plan(self):
        job = self.job
        base = self.folder / 'base'
        if 'base' not in job:
            self.folder.mkdir(mode=0o700)
            self.command(ROOT, 'git', 'fetch', 'origin', 'refs/heads/main')
            job['base'] = self.command(ROOT, 'git', 'rev-parse', 'FETCH_HEAD^{commit}')
            self.command(ROOT, 'git', 'worktree', 'add', '--detach', base, job['base'])
            self.save()
        if 'requirements' not in job:
            job.update(self.agent('Planner', base))
            self.save()
        limit = 3 if budget() >= 50 else 1
        result = self.agent('Coordinator', base, max_plans=limit)
        if result['question']:
            question = gh.comment(job['number'], result['question'])
            job.update(question=question['id'], status='question')
            return
        plans = list(dict.fromkeys(x.strip() for x in result['plans'] if x.strip()))[:limit]
        if not plans:
            raise ValueError('no plans')
        job['dsp'] = result['dsp']
        prefix = 'experiment' if len(plans) > 1 or job['dsp'] else job['prefix']
        for i, plan in enumerate(plans, 1):
            branch = f"{prefix}/factory-{job['number']}-{i}"
            job['variants'].append(dict(index=i, branch=branch, plan=plan, phase='new',
                                        retries=0, findings=[], seen=[], feedback=''))

    def demo(self, cwd, name):
        self.build(cwd, 'demo')
        shutil.copyfile(cwd / 'out/BloomEP-Motion.wav', self.folder / f'{name}.wav')

    def review(self, cwd, v, context):
        try:
            output = self.build(cwd, 'test')
        except subprocess.CalledProcessError as exc:
            retry(v, exc.output[-4000:])
            return
        with ThreadPoolExecutor(max_workers=2) as pool:
            parallel = budget() >= 70
            reviewer = pool.submit(self.agent, 'Reviewer', cwd, **context)
            if not parallel:
                reviewer.result()
            qa = self.agent('QA', cwd, tests=output[-4000:], **context)
            defects = [s for s in [reviewer.result()['defects'], qa['defects']] if s.strip()]
        v['findings'].extend(defects)
        v.update(phase='decision' if defects else 'publish', defects=defects)

    def publish(self, cwd, v):
        job = self.job
        number = job['number']
        branch = v['branch']
        text = f"Refs #{number}\n\n{v['plan']}\n\n{v['summary']}\n\nmake test 成功。CI・実機確認待ち。"
        if job['dsp']:
            if not (self.folder / 'base.wav').exists():
                self.demo(self.folder / 'base', 'base')
            self.demo(cwd, v['index'])
            text += (f"\n\n基準 {job['base']} と同じ motion.cpp、48 kHz ステレオ。"
                     f"Mac の `~/Library/Application Support/BloomEPFactory/{number}/` "
                     f"の `base.wav` と `{v['index']}.wav` を比較してください。")
        self.ttl()
        if not gh.eligible(gh.api(f'/issues/{number}')):
            raise RuntimeError('issue no longer eligible')
        if 'pr' in v:
            pr = gh.pull(v['pr'], branch)
            if pr['state'] != 'open' or pr['head']['sha'] != v['sha']:
                raise RuntimeError('PR changed')
        self.command(cwd, 'git', 'diff', '--exit-code')
        self.command(cwd, 'git', 'diff', '--cached', '--check')
        self.command(cwd, 'git', 'commit', '-m', f"Bloom EP #{number} 案 {v['index']}")
        v['sha'] = self.command(cwd, 'git', 'rev-parse', 'HEAD')
        self.save()
        self.command(cwd, 'git', 'push', 'origin', f'HEAD:refs/heads/{branch}')
        if 'pr' in v:
            update = gh.comment(v['pr'], text)
            v['seen'].append(f"issue:{update['id']}")
        else:
            pr = gh.api('/pulls', method='POST', title=f"#{number} 案{v['index']} {job['title'][:140]}",
                        body=text, head=branch, base='main', draft=True)
            v['pr'] = pr['number']
            self.save()
            gh.comment(number, f"案 {v['index']} → #{v['pr']}\n\n{v['plan']}")
        v.update(phase='ci', feedback='')

    def step(self, v):
        job = self.job
        cwd = self.folder / str(v['index'])
        context = dict(index=v['index'], plan=v['plan'], feedback=v['feedback'])
        if v['phase'] == 'new':
            self.command(ROOT, 'git', 'worktree', 'add', '-b', v['branch'], cwd, job['base'])
            v['phase'] = 'develop'
            self.save()
        if self.command(cwd, 'git', 'branch', '--show-current') != v['branch']:
            raise RuntimeError('worktree branch changed')
        if self.command(cwd, 'git', 'rev-parse', 'HEAD') != v.get('sha', job['base']):
            raise RuntimeError('worktree HEAD changed')
        if v['phase'] == 'develop':
            if not v['feedback'] or v.get('clean_required'):
                if self.command(cwd, 'git', 'status', '--porcelain'):
                    raise RuntimeError('unexpected local changes')
            v.update(self.agent('Developer', cwd, **context))
            v.pop('clean_required', None)
            self.command(cwd, 'git', 'add', '-A')
            paths = self.command(cwd, 'git', 'diff', '--cached', '--name-only', '--no-renames', '-z')
            if not paths:
                raise RuntimeError('empty change')
            for path in filter(None, paths.split('\0')):
                if (not path.endswith(('.cpp', '.h', '.md', '.html', '.txt'))
                        or path in ('AGENTS.md', 'CMakeLists.txt', 'motion.cpp')
                        or path.startswith('.') or (cwd / path).is_symlink()):
                    raise ValueError(f'unsupported change: {path}')
                if path in ('Engine.h', 'Cabinet.h', 'Plugin.cpp', 'Presets.h'):
                    job['dsp'] = True
            v['phase'] = 'review'
        elif v['phase'] == 'review':
            self.review(cwd, v, context)
        elif v['phase'] == 'decision':
            decision = self.agent('Decision', cwd, defects=v['defects'], **context)
            if decision['repair'].strip():
                retry(v, decision['repair'])
                v.setdefault('accepted_findings', []).extend(v['defects'])
            else:
                v['phase'] = 'publish'
        elif v['phase'] == 'publish':
            self.publish(cwd, v)
        else:
            raise ValueError('unexpected phase')

    def run(self):
        if not self.job['variants']:
            self.plan()
            self.save()
        for v in self.job['variants']:
            while v['phase'] not in ('ci', 'reviewed', 'closed'):
                self.ttl()
                self.step(v)
                self.save()
