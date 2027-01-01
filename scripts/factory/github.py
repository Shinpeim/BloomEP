"""Bloom EP GitHub boundary. Only owner-authored input reaches workers."""
import json
import re
import subprocess

REPO = 'Shinpeim/BloomEP'
OWNER = 876988
EXCLUDE = {'idea', 'verification', 'factory:blocked', 'factory:running', 'factory:review'}


def api(path='', *, method='GET', **fields):
    cmd = ['gh', 'api', f'repos/{REPO}{path}', '--method', method]
    if fields:
        cmd += ['--input', '-']
    result = subprocess.run(cmd, input=json.dumps(fields) if fields else None,
                            capture_output=True, text=True, timeout=45, check=True)
    return json.loads(result.stdout) if result.stdout else None


def pages(path):
    separator = '&' if '?' in path else '?'
    page = 1
    while True:
        rows = api(f'{path}{separator}per_page=100&page={page}')
        yield from rows
        if len(rows) < 100:
            return
        page += 1


def owned(item):
    return item['user']['id'] == OWNER and not item.get('performed_via_github_app')


def eligible(item):
    return (item['number'] != 16 and 'pull_request' not in item and owned(item)
            and item['state'] == 'open'
            and not EXCLUDE.intersection(label['name'] for label in item['labels']))


def commands(number, seen):
    events = []
    for kind, path in [('issue', f'/issues/{number}/comments'),
                       ('review', f'/pulls/{number}/reviews'),
                       ('line', f'/pulls/{number}/comments')]:
        for item in pages(path):
            ident = f"{kind}:{item['id']}"
            if ident in seen or not owned(item) or item.get('state') in ('PENDING', 'DISMISSED'):
                continue
            body = item.get('body') or ''
            match = re.search(r'^/fix(?:[ \t]+|\r?\n)(\S[\s\S]*)', body, re.M)
            if match:
                events.append((item.get('submitted_at') or item.get('created_at'), ident,
                               match[1].strip()))
    return sorted(events)


def comment(number, body):
    return api(f'/issues/{number}/comments', method='POST', body=body)


def pull(number, branch):
    pr = api(f'/pulls/{number}')
    if (not owned(pr) or pr['head']['repo']['full_name'] != REPO
            or pr['head']['ref'] != branch or pr['base']['ref'] != 'main'):
        raise ValueError('PR identity changed')
    return pr


def checks(sha):
    runs = api(f'/commits/{sha}/check-runs?filter=latest&per_page=100')['check_runs']
    ci = {r['name']: r for r in runs if r['app']['slug'] == 'github-actions'}
    names = ('test', 'macOS plugins')
    for name in names:
        run = ci.get(name)
        if run and run['conclusion'] not in (None, 'success'):
            job = api(f"/actions/jobs/{run['id']}")
            failed = [step['name'] for step in job['steps'] if step['conclusion'] == 'failure']
            return f"CI {name} {run['conclusion']}。失敗した工程 {failed}"
    return 'passed' if all(ci.get(k, {}).get('conclusion') == 'success' for k in names) else 'waiting'
