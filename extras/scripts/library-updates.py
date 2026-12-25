"""Compares the versions of the image libraries with the current ones in vcpkg. Exit code 1 if there are newer ones."""
import json
import pathlib
import sys
import urllib.request

ROOT = pathlib.Path(__file__).resolve().parents[2]
URL = 'https://raw.githubusercontent.com/microsoft/vcpkg/{}/ports/{}/vcpkg.json'
# Libraries that are used by the libraries in vcpkg.json and read data from image files
INDIRECT = ['brotli', 'dav1d', 'highway', 'jasper', 'libde265', 'plutovg', 'zlib']


def port(revision, name):
	with urllib.request.urlopen(URL.format(revision, name), timeout=30) as response:
		data = json.load(response)
	version = next(value for key, value in data.items() if key.startswith('version'))
	return f"{version}#{data.get('port-version', 0)}"


manifest = json.loads((ROOT / 'vcpkg.json').read_text())
names = [d if isinstance(d, str) else d['name'] for d in manifest['dependencies']] + INDIRECT
outdated = 0
for name in sorted(names):
	used, latest = port(manifest['builtin-baseline'], name), port('master', name)
	patched = ' (patched copy in extras/vcpkg-ports)' if (ROOT / 'extras/vcpkg-ports' / name).is_dir() else ''
	print(f"{'ok ' if used == latest else 'NEW'} {name}: {used}" + ('' if used == latest else f' -> {latest}') + patched)
	outdated += used != latest
sys.exit(1 if outdated else 0)
