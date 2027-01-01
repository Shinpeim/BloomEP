"""Read subscription limits without starting a model turn."""
import json
import os
import subprocess
import sys
import time

CODEX_ENV = {k: v for k, v in os.environ.items() if k in (
    'PATH', 'HOME', 'USER', 'LANG', 'TMPDIR', 'CODEX_HOME', 'SHELL')}


def read_server():
    with subprocess.Popen(['codex', 'app-server', '--forced-login-method', 'chatgpt'],
                          stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          env=CODEX_ENV, text=True) as proc:
        def rpc(method, params, ident=None):
            msg = dict(method=method, params=params)
            if ident is not None:
                msg['id'] = ident
            print(json.dumps(msg), file=proc.stdin, flush=True)
            if ident is not None:
                for line in proc.stdout:
                    reply = json.loads(line)
                    if reply.get('id') == ident:
                        return reply['result']
                raise RuntimeError('app-server disconnected')

        try:
            rpc('initialize', {'clientInfo': dict(name='bloom_factory', version='1')}, 1)
            rpc('initialized', {})
            account = rpc('account/read', {'refreshToken': False}, 2)['account']
            if account['type'] != 'chatgpt':
                raise ValueError('ChatGPT login required')
            return rpc('account/rateLimits/read', {}, 3)['rateLimits']
        finally:
            proc.terminate()


def remaining(limits, now):
    if limits.get('spendControlReached') or limits.get('rateLimitReachedType'):
        return None
    if limits.get('limitId') not in (None, 'codex'):
        return None
    weekly = None
    for key in ('primary', 'secondary'):
        window = limits.get(key)
        if not window:
            continue
        used = window['usedPercent']
        if type(used) not in (int, float) or not 0 <= used < 100:
            return None
        if window['windowDurationMins'] == 10080:
            reset = window['resetsAt']
            if type(reset) is int and now < reset <= now + 604800:
                weekly = 100 - used
    return weekly


def read():
    try:
        result = subprocess.run([sys.executable, __file__], capture_output=True,
                                timeout=25, check=True)
        return remaining(json.loads(result.stdout), time.time())
    except (OSError, subprocess.SubprocessError, ValueError, KeyError, TypeError, AttributeError):
        return None


if __name__ == '__main__':
    print(json.dumps(read_server()))
