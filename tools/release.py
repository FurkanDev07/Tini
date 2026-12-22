#!/usr/bin/env python3
"""Package or audit one release, without ever involving a signing key."""
import argparse
from hashlib import sha256
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile
import time
from zipfile import BadZipFile, ZIP_DEFLATED, ZipFile, ZipInfo

from version import ROOT, numbers, version_check

NOTICES = ('licenses/README.md', 'licenses/THIRD-PARTY-NOTICES.txt',
           'licenses/GCC-Runtime-Exception-3.1.txt', 'licenses/GPL-3.0.txt')
WIN_FILES = ('Tini.exe', 'README.md', 'LICENSE', *NOTICES)
SUMS = 'SHA256SUMS.txt'


def check(condition, message):
    if not condition:
        raise ValueError(message)


def run(*args):
    result = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            text=True, encoding='utf-8', errors='replace')
    check(result.returncode == 0, f'{Path(args[0]).name}: {result.stdout.strip()}')
    return result.stdout


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def filenames(version):
    return f'Tini-v{version}-Windows-x64.zip', f'Tini-v{version}-Android.apk'


def require_file(path):
    check(path.is_file() and not path.is_symlink(), f'Dosya yok veya bağlantı: {path.name}')
    return path


def check_archive(archive):
    names = archive.namelist()
    check(len(names) == len(set(names)), 'Arşivde yinelenen ad var.')
    for name in names:
        check('\\' not in name and not name.startswith('/') and '..' not in name.split('/'),
              'Arşivde geçersiz dosya adı.')
    check(sum(item.file_size for item in archive.infolist()) < 64 * 1024 * 1024,
          'Beklenmedik arşiv boyutu.')
    check(archive.testzip() is None, 'Arşiv CRC hatası.')
    return set(names)


def check_exe(data, version):
    def value(fmt, offset):
        return struct.unpack_from(fmt, data, offset)[0]

    pe = value('<I', 0x3c)
    opt = pe + 24
    check(data[:2] == b'MZ' and data[pe:pe+4] == b'PE\0\0' and value('<H', pe + 4) == 0x8664
          and value('<H', opt) == 0x20b and value('<H', opt + 68) == 2, 'Windows x64 GUI bekleniyordu.')
    check(value('<H', opt + 70) & 0x160 == 0x160, 'ASLR, yüksek entropi veya NX eksik.')
    a, b, c = numbers(version)
    fixed = struct.pack('<II', 0xFEEF04BD, 0x10000) + struct.pack('<II', (a << 16) | b, c << 16) * 2
    check(fixed in data and f'version="{version}.0"'.encode() in data, 'Windows sürümü uyuşmuyor.')
    for word in ('Tını · USB ses aktarımı', 'Tini.exe', version, 'Port yenileniyor, lütfen bekleyin!',
                 'Kulaklık tuşları', 'Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager'):
        check(word.encode('utf-16le') in data, f'EXE kaynağı eksik: {word}')
    for token in (b'TNC2', b'TNR2', b'FromPC', b'FromPhone', b'<requestedExecutionLevel level="asInvoker"'):
        check(token in data, 'Beklenmedik EXE içeriği.')
    for token in (b'127.0.0.1', b'usb-fixture', b'012345\0'):
        check(token not in data, 'Test programı dağıtıma giremez.')
    tool = shutil.which('x86_64-w64-mingw32-objdump') or 'objdump'
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / 'Tini.exe'
        exe.write_bytes(data)
        imports = run(tool, '-p', exe)
    dlls = {s.strip().lower() for s in re.findall(r'DLL Name: (.*)', imports)}
    os_dlls = {'avrt.dll', 'bcrypt.dll', 'dwmapi.dll', 'gdi32.dll', 'gdiplus.dll', 'iphlpapi.dll',
               'kernel32.dll', 'mmdevapi.dll', 'msvcrt.dll', 'ole32.dll', 'shell32.dll', 'user32.dll',
               'winmm.dll', 'ws2_32.dll', 'api-ms-win-core-winrt-l1-1-0.dll', 'api-ms-win-core-winrt-string-l1-1-0.dll'}
    check(dlls and not (dlls - os_dlls), f'Beklenmedik DLL listesi: {dlls - os_dlls}')
    for api in ('ActivateAudioInterfaceAsync', 'BCryptEncrypt', 'GetAdaptersAddresses', 'RoInitialize', 'SendInput'):
        check(api in imports, f'Windows çağrısı eksik: {api}')
    print(f'Windows {version} · PE32+ x64 · {len(dlls)} sistem DLL’i · SHA-256 {sha256(data).hexdigest()}')


def check_windows(path, version):
    with ZipFile(path) as archive:
        check(check_archive(archive) == set(WIN_FILES), 'Windows ZIP dosya listesi farklı.')
        exe = archive.read('Tini.exe')
        check_exe(exe, version)
        for name in ('LICENSE', *NOTICES):
            text = archive.read(name)
            check(bool(text), f'Boş lisans dosyası: {name}')
            if name in ('LICENSE', 'licenses/THIRD-PARTY-NOTICES.txt'):
                check(text in exe, f'EXE’de {name} eksik.')
        check(archive.read('LICENSE') == (ROOT / 'LICENSE').read_bytes(), 'MIT metni farklı.')
        check(f'Tını {version}' in archive.read('README.md').decode('utf-8'), 'Windows kılavuz sürümü farklı.')


def check_android(path, version):
    sdk = os.environ.get('ANDROID_SDK_ROOT') or os.environ.get('ANDROID_HOME')
    check(sdk, 'ANDROID_SDK_ROOT veya ANDROID_HOME ayarlanmalı.')
    tools = Path(sdk).resolve() / 'build-tools' / '36.0.0'
    with ZipFile(path) as archive:
        names = check_archive(archive)
        check({'AndroidManifest.xml', 'classes.dex', 'resources.arsc', 'assets/LICENSE'} <= names, 'APK eksik.')
        check(archive.read('assets/LICENSE') == (ROOT / 'LICENSE').read_bytes(), 'APK MIT metni farklı.')
        check(all(n in ('AndroidManifest.xml', 'resources.arsc', 'assets/LICENSE', 'classes.dex') or
                  n.startswith(('res/', 'META-INF/')) for n in names), 'APK içinde beklenmeyen dosya.')
        dex = archive.read('classes.dex')
        check(dex.startswith(b'dex\n') and f'Tını {version}'.encode() in dex, 'DEX sürüm metni farklı.')
        for token in (b'/LongStream;', b'/WirePeer;', b'/RouteCases;'):
            check(token not in dex, 'Test kodu APK’ya giremez.')
    a, b, c = numbers(version)
    info = run(tools / 'aapt2', 'dump', 'badging', path)
    for field in ("package: name='tr.tini.usb'", f"versionName='{version}'", f"versionCode='{a*10000+b*100+c}'",
                  "minSdkVersion:'26'", "targetSdkVersion:'36'", "application-label:'Tını'"):
        check(field in info, f'Android alanı farklı: {field}')
    check('android.permission.RECORD_AUDIO' not in info, 'Beklenmeyen mikrofon izni.')
    run(tools / 'zipalign', '-c', '4', path)
    cert = run(tools / 'apksigner', 'verify', '--verbose', '--print-certs', path)
    for schema in ('v2', 'v3'):
        check(re.search(fr'Verified using {schema} scheme .*: true', cert), f'İmza şeması eksik: {schema}')
    signer = (ROOT / 'android/SIGNER.sha256').read_text(encoding='utf-8').strip().lower()
    found = re.findall(r'^Signer #\d+ certificate SHA-256 digest: ([a-f0-9]{64})$', cert, re.M)
    check(found == [signer], 'Sertifika android/SIGNER.sha256 ile uyuşmuyor.')
    print(f'Android {version} · imza v2/v3 · hizalama ve sertifika doğrulandı.')


def make_zip(source, target, version):
    readme = require_file(ROOT / 'windows/README.md').read_text(encoding='utf-8')
    readme = readme.replace('# Tını · Windows x64', f'# Tını {version} · Windows x64', 1)
    readme = readme.replace('`Android.apk` ile biten dosyasını', f'`{filenames(version)[1]}` dosyasını', 1)
    files = {'Tini.exe': require_file(source).read_bytes(), 'README.md': readme.encode('utf-8')}
    for name in WIN_FILES[2:]:
        files[name] = require_file(ROOT / name).read_bytes()
    stamp = time.gmtime(int(os.environ.get('SOURCE_DATE_EPOCH', time.time())))[:6]
    with ZipFile(target, 'x') as archive:
        for name, data in files.items():
            entry = ZipInfo(name, stamp)
            entry.create_system, entry.external_attr = 0, 0x20
            archive.writestr(entry, data, compress_type=ZIP_DEFLATED, compresslevel=9)


def sums(path, version):
    return ''.join(f'{digest(require_file(path / n))}  {n}\n' for n in filenames(version))


def verify(path, version):
    expected = require_file(path / SUMS).read_text(encoding='ascii')
    check(expected == sums(path, version), 'Dağıtım dosyaları SHA256SUMS.txt ile uyuşmuyor.')
    windows, android = filenames(version)
    check_windows(path / windows, version)
    check_android(path / android, version)
    print(expected, end='')


def package(folder, version, replace):
    windows, android = filenames(version)
    if not replace:
        for name in (windows, android, SUMS):
            check(not (folder / name).exists(), 'Dağıtım zaten var. Yayımlanmış bir sürümü değiştirme.')
    # Only explicitly selected files are ever copied. Never copy a source directory or a key store.
    with tempfile.TemporaryDirectory(dir=folder) as tmp:
        staging = Path(tmp)
        make_zip(ROOT / 'build/Tini.exe', staging / windows, version)
        shutil.copyfile(require_file(ROOT / 'build/Tini.apk'), staging / android)
        (staging / SUMS).write_text(sums(staging, version), encoding='ascii')
        verify(staging, version)
        for name in (windows, android, SUMS):
            (staging / name).replace(folder / name)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('command', choices=('package', 'verify'))
    parser.add_argument('--replace', action='store_true', help='Yalnızca henüz yayımlanmamış çıktıları değiştir')
    args = parser.parse_args()
    version = version_check()
    folder = ROOT / 'releases' / f'v{version}'
    notes = require_file(folder / 'README.md')
    check(f'v{version}' in notes.read_text(encoding='utf-8'), 'Sürüm notlarını kontrol et.')
    if args.command == 'package':
        package(folder, version, args.replace)
    else:
        verify(folder, version)
    print('OK · ' + str(folder.relative_to(ROOT)))


if __name__ == '__main__':
    try:
        main()
    except (ValueError, OSError, struct.error, KeyError, BadZipFile) as error:
        raise SystemExit(f'Hata: {error}')
