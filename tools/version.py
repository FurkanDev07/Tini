#!/usr/bin/env python3
"""Check/bump the public version. Protocol identifiers and historical releases stay untouched."""
import argparse
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
VERSION_FILE = ROOT / 'VERSION'


def numbers(version):
    if not re.fullmatch(r'(?:0|[1-9]\d{0,4})\.(?:0|[1-9]\d?)\.(?:0|[1-9]\d?)', version, re.ASCII):
        raise ValueError('Sürüm X.Y.Z biçiminde olmalı; Y ve Z en fazla 99 olabilir.')
    major, minor, patch = map(int, version.split('.'))
    if major > 65535 or major == minor == patch == 0:
        raise ValueError('Geçersiz sürüm numarası.')
    return major, minor, patch


def fields(version):
    a, b, c = numbers(version)
    return {
        'android/app/AndroidManifest.xml': [
            (r'android:versionName="[0-9.]+"', f'android:versionName="{version}"'),
            (r'android:versionCode="\d+"', f'android:versionCode="{a*10000+b*100+c}"')],
        'android/app/src/tr/tini/usb/PhoneService.java': [
            (r'APP_VERSION="[0-9.]+"', f'APP_VERSION="{version}"')],
        'windows/base.hpp': [
            (r'TINI_VERSION_W L"[0-9.]+"', f'TINI_VERSION_W L"{version}"')],
        'windows/tini.manifest': [
            (r'processorArchitecture="amd64" version="[0-9.]+"',
             f'processorArchitecture="amd64" version="{version}.0"')],
        'windows/tini.rc': [
            (r'FILEVERSION [0-9,]+', f'FILEVERSION {a},{b},{c},0'),
            (r'PRODUCTVERSION [0-9,]+', f'PRODUCTVERSION {a},{b},{c},0'),
            (r'VALUE "FileVersion", "[0-9.]+', f'VALUE "FileVersion", "{version}'),
            (r'VALUE "ProductVersion", "[0-9.]+', f'VALUE "ProductVersion", "{version}')]
    }


def version_check(update=None):
    current = VERSION_FILE.read_text(encoding='utf-8').strip()
    numbers(current)
    target = update or current
    if update and numbers(target) <= numbers(current):
        raise ValueError('Yeni sürüm geçerli sürümden büyük olmalı.')
    edits = {}
    for file, rules in fields(target).items():
        path = ROOT / file
        before = after = path.read_text(encoding='utf-8')
        for pattern, value in rules:
            after, n = re.subn(pattern, lambda _: value, after)
            if n != 1:
                raise ValueError(f'Beklenmeyen sürüm alanı: {file} ({pattern})')
        if after != before:
            edits[path] = after
    if edits and not update:
        raise ValueError('VERSION ile uyuşmayan dosyalar: ' + ', '.join(str(p.relative_to(ROOT)) for p in edits))
    if update:
        for path, data in edits.items():
            path.write_text(data, encoding='utf-8')
        VERSION_FILE.write_text(target + '\n', encoding='utf-8')
    return target


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--set', dest='update', metavar='X.Y.Z', help='Kaynak sürümünü artır')
    try:
        print(version_check(ap.parse_args().update))
    except ValueError as exc:
        raise SystemExit(str(exc))
