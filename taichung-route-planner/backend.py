"""Compile and invoke the C++ solver without shell interpolation."""
from pathlib import Path
import json
import shutil
import subprocess
import tempfile
import threading

ROOT = Path(__file__).resolve().parent

class Engine:
    def __init__(self):
        compiler = shutil.which('g++')
        if not compiler:
            raise RuntimeError('找不到 g++。請安裝 GCC/MinGW-w64，或確認 packages.txt 已部署。')
        self.temp = tempfile.TemporaryDirectory(prefix='taichung_solver_')
        self.exe = Path(self.temp.name) / 'solver.exe'
        self.lock = threading.Lock()
        subprocess.run([compiler, '-std=c++17', '-O2', str(ROOT/'solver_cli.cpp'), '-o', str(self.exe)], check=True, capture_output=True, text=True, timeout=90)
        self.spots = self._call(['--spots'])

    def _call(self, args=(), data=None):
        with self.lock:
            p = subprocess.run([str(self.exe), *args], input=data, capture_output=True, text=True, check=True, timeout=20)
        return json.loads(p.stdout)

    def solve(self, days, x, y, budget, ids):
        ids = list(ids)
        if not ids or len(set(ids)) != len(ids):
            raise ValueError('請選擇至少一個景點，且不可重複。')
        data = f'{int(days)} {int(x)} {int(y)} {float(budget):.12g} {len(ids)}\n' + ' '.join(str(int(i)) for i in ids) + '\n'
        return self._call(data=data)
