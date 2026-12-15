"""Run both test peers on localhost. No USB cable or audio device required."""
import os
from pathlib import Path
import subprocess as sp

base = Path(os.environ['Q'])
launcher = os.environ.get('WINE', 'wine64')
with sp.Popen(['java', '-Xmx52m', '-cp', str(base/'unit'), 'tr.tini.usb.WirePeer'],
              stdout=sp.PIPE, text=True) as server:
    try:
        if server.stdout.readline().strip() != 'READY':
            raise RuntimeError('Test alıcısı başlatılamadı.')
        for code, expected in [('111111', 8), ('012345', 0)]:
            client = sp.run([launcher, str(base/'peer.exe'), '45281', code], timeout=45)
            if client.returncode != expected:
                raise RuntimeError('Beklenmeyen istemci sonucu: ' + str(client.returncode))
        output, _ = server.communicate(timeout=8)
        print(output, end='')
        if server.returncode or 'Wrong PIN rejected' not in output or output.count('audio PASS: 270') != 3 or 'commands=27' not in output:
            raise RuntimeError('Şifreli ses denetimi başarısız.')
    finally:
        if server.poll() is None:
            server.terminate()
