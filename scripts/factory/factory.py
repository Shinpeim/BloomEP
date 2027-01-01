"""Bloom EP issue poller. Defaults to read-only discovery."""
import argparse
import datetime
import fcntl
import json
import os
import subprocess
import time
import traceback

import github as gh
import quota
from pipeline import Pipeline, budget, retry
from workers import HOME, ROOT, Paused, orca


def preflight():
    if gh.api()['owner']['id'] != gh.OWNER:
        raise RuntimeError('repository owner changed')
    user = subprocess.check_output(['gh', 'api', 'user', '--jq', '.id'], timeout=30)
    if int(user) != gh.OWNER:
        raise RuntimeError('gh login mismatch')
    for flag in ([], ['--push']):
        url = subprocess.check_output(['git', 'remote', 'get-url', *flag, 'origin'],
                                      cwd=ROOT, text=True).strip()
        if url.removesuffix('.git') not in [prefix + gh.REPO for prefix in
                                           ('ssh://git@github.com/', 'git@github.com:', 'https://github.com/')]:
            raise RuntimeError('unexpected origin')
    subprocess.run([orca(), '--environment', 'local', 'worktree', 'show', '--worktree',
                    f'path:{ROOT}', '--json'], stdout=subprocess.DEVNULL, check=True, timeout=20)


def candidates(jobs):
    return [item for item in gh.pages('/issues?state=open&sort=created&direction=asc')
            if gh.eligible(item) and str(item['number']) not in jobs]


def new_job(item, left, day):
    prefix = 'fix' if any(l['name'] == 'bug' for l in item['labels']) else 'feature'
    return dict(number=item['number'], title=item['title'], prefix=prefix, day=day,
                request=item['title'] + '\n' + (item['body'] or ''), seconds=0,
                interventions=0, variants=[], start_left=left, status='ready')


def reconcile(job, item):
    number = job['number']
    variants = job['variants']
    prs = [(v, gh.pull(v['pr'], v['branch'])) for v in variants if 'pr' in v]
    for winner, pr in prs:
        if pr['merged']:
            for other, sibling in prs:
                if sibling['state'] == 'open' and not sibling['merged']:
                    if sibling['head']['sha'] != other['sha']:
                        raise RuntimeError('sibling changed')
                    gh.api(f"/pulls/{other['pr']}", method='PATCH', state='closed')
            reason = f"#{winner['pr']} が main にマージされたため、この案を採用しました。"
            if len(prs) > 1:
                reason += '同じ実験の他案は終了しました。'
            gh.comment(number, reason + ' 試聴結果・選定理由・実機確認はこの Issue に記録してください。')
            job.update(status='done', winner=winner['pr'])
            return
    if not gh.eligible(item):
        return
    if job['status'] == 'question':
        for answer in gh.pages(f'/issues/{number}/comments'):
            if answer['id'] > job['question'] and gh.owned(answer) and answer.get('body'):
                job['request'] += '\n回答\n' + answer['body']
                job['interventions'] += 1
                job.pop('requirements', None)
                job['status'] = 'ready'
                return
        return
    if job['status'] == 'ready':
        return
    for v, pr in prs:
        if pr['state'] == 'closed':
            v['phase'] = 'closed'
            continue
        if pr['head']['sha'] != v['sha']:
            raise RuntimeError('unexpected remote HEAD')
        if v['phase'] == 'ci':
            result = gh.checks(v['sha'])
            if result not in ('passed', 'waiting'):
                retry(v, result)
                v['clean_required'] = True
                job['status'] = 'ready'
                return
            if result == 'passed':
                v['phase'] = 'reviewed'
        if v['phase'] == 'reviewed':
            commands = gh.commands(v['pr'], v['seen'])
            if commands:
                _, ident, request = commands[0]
                v['seen'].append(ident)
                v.update(phase='develop', feedback=request, clean_required=True)
                job['interventions'] += 1
                job['status'] = 'ready'
                return
    if variants and all(v['phase'] == 'closed' for v in variants):
        job['status'] = 'done'


class Factory:
    def __init__(self):
        self.path = HOME / 'jobs.json'
        self.jobs = json.loads(self.path.read_text()) if self.path.exists() else {}

    def save(self):
        temp = self.path.with_suffix('.tmp')
        temp.write_text(json.dumps(self.jobs, ensure_ascii=False, indent=2))
        temp.replace(self.path)

    def run(self, job):
        job['status'] = 'running'
        self.save()
        start = time.time()
        try:
            Pipeline(job, self.save).run()
            if job['status'] == 'running':
                job['status'] = 'watch'
        except Paused:
            job['status'] = 'ready'
        except Exception as exc:
            job.update(status='blocked', error=str(exc))
            traceback.print_exc()
            if isinstance(exc, subprocess.CalledProcessError):
                print(exc.output)
        finally:
            job['seconds'] += time.time() - start
            job['end_left'] = quota.read()
            job['estimated_points'] = None
            if job['end_left'] is not None:
                job['estimated_points'] = job['start_left'] - job['end_left']
            self.save()

    def poll(self):
        preflight()
        pending = []
        for job in self.jobs.values():
            if job['status'] == 'running':
                job.update(status='blocked', error='interrupted')
                self.save()
            if job['status'] in ('done', 'blocked'):
                continue
            item = gh.api(f"/issues/{job['number']}")
            if job['status'] in ('watch', 'question') or any('pr' in v for v in job['variants']):
                try:
                    reconcile(job, item)
                except (RuntimeError, ValueError) as exc:
                    job.update(status='blocked', error=str(exc))
                self.save()
            if job['status'] == 'ready' and gh.eligible(item):
                pending.append(job)
        if pending:
            left = budget()
            for job in pending:
                active = next((v for v in job['variants']
                               if v['phase'] not in ('ci', 'reviewed', 'closed')), None)
                if active and active['index'] > 1 and left < 50:
                    continue
                self.run(job)
                break
            return
        day = datetime.date.today().isoformat()
        if sum(j['day'] == day for j in self.jobs.values()) < 3:
            items = candidates(self.jobs)
            if items:
                job = new_job(items[0], budget(), day)
                self.jobs[str(job['number'])] = job
                self.run(job)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--once', action='store_true')
    mode.add_argument('--watch', action='store_true')
    args = parser.parse_args()
    os.umask(0o077)
    HOME.mkdir(parents=True, exist_ok=True)
    with (HOME / 'lock').open('a') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        factory = Factory()
        if not (args.once or args.watch):
            preflight()
            for item in candidates(factory.jobs):
                print(f"#{item['number']} {item['title']}")
            return
        while True:
            try:
                factory.poll()
            except Paused as exc:
                print(f'Paused: {exc}', flush=True)
            except Exception:
                if args.once:
                    raise
                traceback.print_exc()
            if not args.watch:
                return
            time.sleep(60)


if __name__ == '__main__':
    main()
