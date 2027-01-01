"""Opt-in smoke test. No GitHub operations."""
import time

import quota
import workers

if __name__ == '__main__':
    if (quota.read() or 0) < 30:
        raise SystemExit('Insufficient or unknown quota')
    workers.HOME.mkdir(mode=0o700, parents=True, exist_ok=True)
    print(workers.run('Planner', workers.ROOT, time.time() + 90,
                      {'task': '接続試験。ツールは使わず requirements に OK とだけ返してください。'}))
