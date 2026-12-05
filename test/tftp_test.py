"""EK-RX74M TFTP サーバ 実機テスト（PC 側、Python 3.14 標準ライブラリのみ）

使い方:
  python test/tftp_test.py [--host 192.168.11.100] [--uartlog PATH] run T01 T02 ...
  python test/tftp_test.py [--host ...] [--uartlog PATH] run all      # T01-T05, T08-T15（手動テストは含まない）
  python test/tftp_test.py selftest                                   # パケット組み立て・解析などの自己チェック（通信なし）
  python test/tftp_test.py [--uartlog PATH] t06 prepare|cut|verify    # 手動: 電源断（T06）
  python test/tftp_test.py [--uartlog PATH] t07 verify                # 手動: 電源再投入後の読み出し（T07）

--uartlog: 別プロセスが追記し続けるボードの UART ログ（1 行 "HH:MM:SS.fff<TAB>text<TAB>[hex]"）。
  各テストの開始時のファイルサイズを目印にし、それ以降に追記された行だけを見る。
  指定しないとボード側ログの確認は UNCHECKED になる（PASS にはしない）。
生成ファイル・結果は test/out/（results.json）。終了コードは FAIL が 1 つもなければ 0。
"""
import argparse
import hashlib
import json
import os
import re
import socket
import subprocess
import sys
import threading
import time
import traceback
from types import SimpleNamespace

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'out')
RRQ, WRQ, DATA, ACK, ERROR = 1, 2, 3, 4, 5
BLK = 512
ABORT_MSG = 'abort by test'
TFTP_EXE = r'C:\Windows\System32\TFTP.EXE'


# ---------------------------------------------------------------- パケット
def _b(s):
    return s if isinstance(s, bytes) else s.encode('utf-8')


def pkt_rq(op, name, mode='octet', extra=b''):
    return op.to_bytes(2) + _b(name) + b'\0' + _b(mode) + b'\0' + extra


def pkt_data(n, payload):
    return DATA.to_bytes(2) + n.to_bytes(2) + payload


def pkt_ack(n):
    return ACK.to_bytes(2) + n.to_bytes(2)


def pkt_error(code, msg):
    return ERROR.to_bytes(2) + code.to_bytes(2) + _b(msg) + b'\0'


def parse(raw):
    """('DATA', blk, payload) / ('ACK', blk) / ('ERROR', code, msg) / ('RRQ'|'WRQ', name, mode, [opts]) / ('?', raw)"""
    op = int.from_bytes(raw[:2]) if len(raw) >= 2 else 0
    if op in (DATA, ACK, ERROR) and len(raw) >= 4:
        n = int.from_bytes(raw[2:4])
        if op == DATA:
            return ('DATA', n, raw[4:])
        if op == ACK:
            return ('ACK', n)
        return ('ERROR', n, raw[4:].split(b'\0')[0].decode('utf-8', 'replace'))
    if op in (RRQ, WRQ):
        f = raw[2:].split(b'\0')
        return ('RRQ' if op == RRQ else 'WRQ', f[0], f[1] if len(f) > 1 else b'', f[2:-1])
    return ('?', raw)


def sha(b):
    return hashlib.sha256(b).hexdigest()


def count_ttl(text):
    # 日本語・文字化けした出力でも "TTL=" は ASCII のまま残る
    return sum(1 for ln in text.splitlines() if 'TTL=' in ln.upper())


# ---------------------------------------------------------------- クライアント
class Tftp:
    """1 ソケットの TFTP クライアント。応答元アドレスをサーバ TID として追う（このサーバはポート 69 のまま返す）"""

    def __init__(self, host, port=69, timeout=2.0, retries=5):
        self.host = socket.gethostbyname(host)
        self.port = port
        self.timeout = timeout
        self.retries = retries          # 0 で再送しない
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.bind(('', 0))
        self.peer = (self.host, port)
        self.resends = 0

    def close(self):
        self.sock.close()

    def send(self, pkt, addr=None):
        self.sock.sendto(pkt, addr or self.peer)

    def recv(self, timeout):
        """ホストからの次のパケット（解析済み）。来なければ None"""
        deadline = time.monotonic() + timeout
        while (left := deadline - time.monotonic()) > 0:
            self.sock.settimeout(left)
            try:
                raw, addr = self.sock.recvfrom(65536)
            except TimeoutError:
                return None
            except ConnectionResetError:    # Windows: 以前の送信への ICMP port unreachable
                continue
            if addr[0] == self.host:
                self.peer = addr
                return parse(raw)
        return None

    def drain(self):
        self.sock.settimeout(0)
        while True:
            try:
                self.sock.recvfrom(65536)
            except ConnectionResetError:
                continue
            except OSError:     # BlockingIOError: 空になった
                return

    def listen(self, sec):
        """sec 秒間受信し続ける。[(経過秒, パケット)]"""
        t0, got = time.monotonic(), []
        while (left := sec - (time.monotonic() - t0)) > 0:
            p = self.recv(left)
            if p is not None:
                got.append((time.monotonic() - t0, p))
        return got

    def _xfer(self, pkt, want):
        """pkt を送り want(p) が真の応答を待つ。タイムアウトで再送。('ok'|'error'|'timeout', p)"""
        self.send(pkt)
        tries = 0
        while True:
            p = self.recv(self.timeout)
            if p is None:
                if tries >= self.retries:
                    return 'timeout', None
                tries += 1
                self.resends += 1
                self.send(pkt)
            elif p[0] == 'ERROR':
                # 再送した重複 ACK に上流は "Wrong block number" を返すが接続は続く
                if not (p[1] == 5 and tries):
                    return 'error', p
            elif want(p):
                return 'ok', p

    def _start(self):
        self.drain()
        self.peer = (self.host, self.port)
        self.resends = 0
        return time.perf_counter()

    def _res(self, k, p, t0, blocks, data=b''):
        return SimpleNamespace(ok=k == 'ok', timeout=k == 'timeout', err=(p[1], p[2]) if k == 'error' else None,
                               ms=(time.perf_counter() - t0) * 1000, blocks=blocks, data=data, resends=self.resends)

    def put(self, name, data, mode='octet', extra=b'', stop_after=None, progress=None):
        """WRQ。stop_after=N なら ACK N を受けたところで（続きを送らず）戻る"""
        t0 = self._start()
        k, p = self._xfer(pkt_rq(WRQ, name, mode, extra), lambda p: p[0] == 'ACK' and p[1] == 0)
        n, blk = len(data) // BLK + 1, 0      # 512 の倍数なら最後に 0 バイトのブロック
        while k == 'ok' and blk < n and blk != stop_after:
            blk += 1
            b = blk & 0xFFFF
            k, p = self._xfer(pkt_data(b, data[(blk - 1) * BLK:blk * BLK]), lambda p: p[0] == 'ACK' and p[1] == b)
            if progress:
                progress(blk)
        return self._res(k, p, t0, blk)

    def get(self, name, mode='octet', extra=b'', stop_after=None):
        """RRQ。stop_after=N なら DATA N に ACK したところで戻る（次の DATA はソケットに残る）"""
        t0 = self._start()
        buf, blk = [], 1
        k, p = self._xfer(pkt_rq(RRQ, name, mode, extra), lambda p: p[0] == 'DATA' and p[1] == 1)
        while k == 'ok':
            buf.append(p[2])
            ack = pkt_ack(blk & 0xFFFF)
            if len(p[2]) < BLK or blk == stop_after:
                self.send(ack)
                break
            blk += 1
            b = blk & 0xFFFF
            k, p = self._xfer(ack, lambda p: p[0] == 'DATA' and p[1] == b)
        return self._res(k, p, t0, blk, b''.join(buf))


# ---------------------------------------------------------------- UART ログ
class UartLog:
    def __init__(self, path):
        self.path = path
        self.pos = 0

    def mark(self):
        self.pos = os.path.getsize(self.path) if self.path and os.path.exists(self.path) else 0

    def lines(self, pos=None):
        """目印以降に追記された完結した行の text 欄"""
        if not self.path or not os.path.exists(self.path):
            return []
        with open(self.path, 'rb') as f:
            f.seek(self.pos if pos is None else pos)
            raw = f.read()
        raw = raw[:raw.rfind(b'\n') + 1]
        out = []
        for ln in raw.decode('utf-8', 'replace').splitlines():
            parts = ln.split('\t')
            out.append(parts[1] if len(parts) >= 2 else ln)
        return out

    def wait(self, pattern, timeout, count=1, pos=None):
        """pattern（正規表現。普通の部分文字列でもよい）に合う行が count 行そろうまで待つ。合った行のリスト"""
        rx = re.compile(pattern)
        deadline = time.monotonic() + timeout
        while True:
            m = [ln for ln in self.lines(pos) if rx.search(ln)]
            if len(m) >= count or time.monotonic() > deadline:
                return m
            time.sleep(0.2)


LOG = UartLog(None)
HOST = '192.168.11.100'


def wait_log(pattern, timeout):
    return LOG.wait(pattern, timeout)


# ---------------------------------------------------------------- テストの枠組み
class T:
    def __init__(self, tid):
        self.id = tid
        self.details = []
        self.timings = {}
        self.fail = False
        self.unchecked = False
        self.summary = ''
        self.t0 = time.monotonic()
        LOG.mark()

    def info(self, msg):
        print('   ' + msg, flush=True)
        self.details.append(msg)

    def check(self, cond, msg):
        self.info(('ok  ' if cond else 'NG  ') + msg)
        if not cond:
            self.fail = True
            self.summary = self.summary or msg
        return cond

    def logcheck(self, pattern, timeout=5, count=1, pos=None):
        if not LOG.path:
            self.unchecked = True
            self.info(f'UNCHECKED log /{pattern}/ (--uartlog なし)')
            return None
        m = LOG.wait(pattern, timeout, count, pos)
        self.check(len(m) >= count, f'log /{pattern}/ x{count}: ' + (m[-1] if m else 'not found'))
        return m

    @property
    def result(self):
        return 'FAIL' if self.fail else 'UNCHECKED' if self.unchecked else 'PASS'

    def as_dict(self):
        return {'id': self.id, 'result': self.result, 'summary': self.summary, 'details': self.details,
                'timings': self.timings, 'elapsed_s': round(time.monotonic() - self.t0, 1)}


def save(name, data):
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, name)
    with open(path, 'wb') as f:
        f.write(data)
    return path


def errs(r):
    return f'ERROR {r.err[0]} {r.err[1]!r}' if r.err else 'TIMEOUT' if r.timeout else ''


def put_ok(t, c, name, data, mode='octet'):
    r = c.put(name, data, mode)
    t.check(r.ok, f'PUT {name!r} {len(data)} B {r.ms:.0f} ms resend={r.resends} {errs(r)}')
    if r.ok:
        save(name, data)
    return r


def get_eq(t, c, name, data, mode='octet'):
    g = c.get(name, mode)
    same = g.ok and g.data == data
    h = f'sha256 {sha(data)} match' if same else f'sha256 expect={sha(data)} got={sha(g.data)}'
    t.check(same, f'GET {name!r} {len(g.data)} B {g.ms:.0f} ms resend={g.resends} {h} {errs(g)}')
    return g


def roundtrip(t, c, name, data, mode='octet'):
    r = put_ok(t, c, name, data, mode)
    return r, (get_eq(t, c, name, data, mode) if r.ok else None)


def ensure_remote(t, c, name, size):
    """ボード上のファイルの中身を返す。なければ作る"""
    g = c.get(name)
    if g.ok:
        t.info(f'existing {name!r} {len(g.data)} B sha256 {sha(g.data)}')
        return g.data
    data = os.urandom(size)
    if not put_ok(t, c, name, data).ok:
        raise RuntimeError(f'cannot create {name}')
    return data


def esc(name):
    return re.escape(name)


def client(**kw):
    return Tftp(HOST, **kw)


# ---------------------------------------------------------------- テスト
def t01(t):
    t.info(f'ping -n 100 -w 1000 {HOST}（約 100 秒）')
    p = subprocess.run(['ping', '-n', '100', '-w', '1000', HOST], capture_output=True, text=True, errors='replace')
    n = count_ttl(p.stdout)
    t.check(n == 100, f'replies with TTL= : {n}/100')
    t.summary = t.summary or f'{n}/100 replies'


SIZES = [0, 1, 511, 512, 513, 1023, 1024, 1025, 65536, 100000, 1048576]


def t02(t):
    c = client()
    t.timings = {'put_ms': {}, 'get_ms': {}}
    for size in SIZES:
        name = f't02_{size}.bin'
        r, g = roundtrip(t, c, name, os.urandom(size))
        t.timings['put_ms'][size] = round(r.ms, 1)
        if g:
            t.timings['get_ms'][size] = round(g.ms, 1)
        t.logcheck(rf"tftp put '{esc(name)}' {size} bytes \d+ ms OK")
        t.logcheck(rf"tftp get '{esc(name)}' {size} bytes \d+ ms OK")
    t.summary = t.summary or f'{len(SIZES)} sizes round-trip'


def t03(t):
    c = client()
    for size in (100000, 700, 200000):
        roundtrip(t, c, 't03.bin', os.urandom(size))
    t.summary = t.summary or 'overwrite 100000 -> 700 -> 200000 B'


def t04(t):
    c = client()
    orig = os.urandom(3000)
    put_ok(t, c, 't04.bin', orig)
    r = c.put('t04.bin', os.urandom(20 * BLK + 100), stop_after=20)
    t.check(r.ok and r.blocks == 20, f'WRQ + 20 blocks ACKed {errs(r)}')
    c.send(pkt_error(0, ABORT_MSG))
    t.logcheck(rf"tftp put 't04\.bin' {20 * BLK} bytes \d+ ms NG \(client error 0 '{ABORT_MSG}'\)")
    get_eq(t, c, 't04.bin', orig)

    ensure_remote(t, c, 't03.bin', 100000)
    g = c.get('t03.bin', stop_after=5)
    t.check(g.ok and g.blocks == 5, f'RRQ t03.bin + 5 ACKs {errs(g)}')
    c.send(pkt_error(0, ABORT_MSG))
    t.logcheck(rf"tftp get 't03\.bin' \d+ bytes \d+ ms NG \(client error 0 '{ABORT_MSG}'\)")
    time.sleep(0.5)
    roundtrip(t, c, 't04_after.bin', os.urandom(1500))
    t.summary = t.summary or 'abort PUT/GET, original kept, recovered'


def t05(t):
    c = client()
    orig = os.urandom(2000)
    put_ok(t, c, 't05.bin', orig)
    r = c.put('t05.bin', os.urandom(10 * BLK), stop_after=3)
    t_last = time.monotonic()
    t.check(r.ok and r.blocks == 3, f'WRQ + 3 blocks then silent {errs(r)}')
    m = t.logcheck(r"tftp put 't05\.bin'.*NG \(timeout\)", timeout=30)
    if m is None:
        time.sleep(15)      # ログを見られないときはサーバのタイムアウト（約 10-11 秒）を待つだけ
    elif m:
        t.timings['put_timeout_s'] = round(time.monotonic() - t_last, 1)
        t.info(f'PUT timeout seen {t.timings["put_timeout_s"]} s after last packet（期待 10-11 s 前後）')
    get_eq(t, c, 't05.bin', orig)

    name = 't02_100000.bin'
    ensure_remote(t, c, name, 100000)
    g = c.get(name, stop_after=2)
    t.check(g.ok and g.blocks == 2, f'RRQ {name} + 2 ACKs, then no ACK {errs(g)}')
    t.info('listening 40 s ...')
    got = c.listen(40)
    d3 = [round(s, 1) for s, p in got if p[0] == 'DATA' and p[1] == 3]
    other = [p[:2] for s, p in got if not (p[0] == 'DATA' and p[1] == 3)]
    t.info(f'DATA 3 received at {d3} s（1 回目 + 再送 {max(len(d3) - 1, 0)} 回、期待 5 回・約 11-16 s）other={other}')
    t.timings['get_retrans'] = max(len(d3) - 1, 0)
    t.timings['get_last_packet_s'] = d3[-1] if d3 else None
    t.check(len(d3) >= 2 and d3[-1] < 35, f'server retransmitted and stopped (retrans={len(d3) - 1})')
    t.logcheck(rf"tftp get '{esc(name)}'.*NG \(timeout\)", timeout=5)
    roundtrip(t, c, 't05_after.bin', os.urandom(3000))
    t.summary = t.summary or f'put timeout ok, get retrans={t.timings["get_retrans"]}'


def t08(t):
    c = client(retries=0)
    for mode in ('netascii', 'mail'):
        for op in ('get', 'put'):
            r = c.get('t08.bin', mode) if op == 'get' else c.put('t08.bin', b'x', mode)
            t.check(r.err is not None, f'{op.upper()} mode={mode}: {errs(r) or "accepted!"}')
    t.logcheck(r"tftp reject get 't08\.bin' \(bad mode\)", count=2)
    t.logcheck(r"tftp reject put 't08\.bin' \(bad mode\)", count=2)
    c.retries = 5
    roundtrip(t, c, 't08.bin', os.urandom(1000), mode='OCTET')
    t.summary = t.summary or 'netascii/mail rejected, OCTET ok'


def t09(t):
    c = client()
    g = c.get('t09_nofile.bin')
    t.check(g.err is not None and g.err[0] == 1, f'GET nonexistent: {errs(g) or "accepted!"}')
    t.logcheck(r"tftp reject get 't09_nofile\.bin' \(lfs err=-2\)")
    t.summary = t.summary or errs(g)


def t10(t):
    c = client()
    small = ensure_remote(t, c, 't02_512.bin', 512)
    big = os.urandom(1 << 20)
    a = client()
    started = threading.Event()
    res = {}

    def run_a():
        try:
            res['r'] = a.put('t10.bin', big, progress=lambda n: n >= 50 and started.set())
        finally:
            started.set()

    th = threading.Thread(target=run_a)
    th.start()
    started.wait(60)
    b = client(retries=0)
    for op, r in (('RRQ', lambda: b.get('t02_512.bin')), ('WRQ', lambda: b.put('t10_b.bin', b'x'))):
        r = r()
        t.check(r.err is not None and 'Only one connection' in r.err[1], f'B {op} during A: {errs(r) or "accepted!"}')
    t.info(f'A still running when B was rejected: {th.is_alive()}')
    th.join()
    r = res.get('r')
    t.check(r is not None and r.ok, f'A PUT t10.bin 1 MiB {r.ms:.0f} ms {errs(r)}' if r else 'A PUT crashed')
    if r and r.ok:
        save('t10.bin', big)
    get_eq(t, c, 't10.bin', big)
    b.retries = 5
    get_eq(t, b, 't02_512.bin', small)
    t.summary = t.summary or 'second client rejected, A completed'


def t11(t):
    c = client(retries=0)
    n64, n65 = 't11_' + 'L' * 60, 't11_' + 'L' * 61
    c.retries = 5
    roundtrip(t, c, n64, os.urandom(700))
    t.logcheck(rf"tftp put '{n64}' 700 bytes \d+ ms OK")
    c.retries = 0
    for name in (n65, 'a/b.bin', 'a\\b.bin', '.x', '.tftp_tmp', ''):
        for op in ('get', 'put'):
            r = c.get(name) if op == 'get' else c.put(name, b'x')
            t.check(r.err is not None, f'{op.upper()} {name!r}: {errs(r) or "accepted!"}')
            if name != n65:     # 65 文字は上流が open の前に断る（ログなし）
                t.logcheck(rf"tftp reject {op} '{esc(name)}' \(bad name\)")
    c.retries = 5
    roundtrip(t, c, 'with space.bin', os.urandom(600))
    name, data = '日本語.bin', os.urandom(800)
    r = c.put(name, data)
    if r.err:
        t.info(f'INFO UTF-8 name rejected cleanly: {errs(r)}')
    else:
        t.check(r.ok, f'PUT {name!r} {errs(r)}')
        if r.ok:
            g = get_eq(t, c, name, data)
            t.info(f'INFO UTF-8 name round-trip {"OK" if g.ok and g.data == data else "NG"}')
    roundtrip(t, c, 't11_after.bin', os.urandom(100))
    t.summary = t.summary or 'name rules ok'


def t12(t):
    c = client()
    t03 = ensure_remote(t, c, 't03.bin', 100000)
    names = [f't12_{i:02d}.bin' for i in range(12)]
    for n in names:     # 前回の残りを空にしておく
        c.put(n, b'')
    ok, total, t0, failed = [], 0, time.monotonic(), None
    for n in names:
        data = os.urandom(4 << 20)
        r = c.put(n, data, progress=lambda b: b % 2048 == 0 and print(f'      {n} {b * BLK >> 20} MiB', flush=True))
        t.info(f'PUT {n} 4 MiB: {"OK" if r.ok else errs(r)} {r.ms / 1000:.1f} s (stored {total >> 20} MiB before)')
        if not r.ok:
            failed = (n, r)
            break
        ok.append((n, data))
        total += len(data)
        save(n, data)
    t.timings = {'stored_bytes': total, 'fill_s': round(time.monotonic() - t0, 1), 'files_ok': len(ok)}
    t.check(failed is not None, f'disk became full after {len(ok)} files ({total} B, {t.timings["fill_s"]} s)')
    if failed:
        n, r = failed
        t.check(r.err is not None and 'error writing file' in r.err[1], f'{n}: {errs(r)}（期待 "error writing file"）')
        t.logcheck(rf"tftp put '{esc(n)}'.*NG \(\w+ err=-28\)", timeout=10)
    for n, data in ok[:1] + ok[1:][-1:]:    # 最初と最後だけ
        get_eq(t, c, n, data)
    get_eq(t, c, 't03.bin', t03)
    for n in names:
        r = c.put(n, b'')
        t.check(r.ok, f'PUT {n} 0 B (free space) {errs(r)}')
    roundtrip(t, c, 't12_00.bin', os.urandom(1 << 20))
    t.summary = t.summary or f'full after {total >> 20} MiB, recovered'


def t13(t):
    c = client()
    pm, gm, fails = [], [], 0
    for i in range(50):
        data = os.urandom(100000)
        r = c.put('t13.bin', data)
        g = c.get('t13.bin') if r.ok else None
        good = r.ok and g.ok and g.data == data
        fails += not good
        pm.append(r.ms)
        if g:
            gm.append(g.ms)
        if not good:
            t.info(f'#{i}: NG put={errs(r)} get={errs(g) if g else "-"} sha ok={bool(g and g.data == data)}')
        elif i % 10 == 9:
            print(f'      {i + 1}/50', flush=True)
    st = lambda v: {'min': round(min(v), 1), 'avg': round(sum(v) / len(v), 1), 'max': round(max(v), 1)} if v else {}
    t.timings = {'put_ms': st(pm), 'get_ms': st(gm), 'fail': fails}
    t.check(fails == 0, f'50 x PUT+GET 100000 B: fail={fails} put_ms={st(pm)} get_ms={st(gm)}')
    t.logcheck(r"tftp put 't13\.bin' 100000 bytes \d+ ms OK", count=50)
    t.logcheck(r"tftp get 't13\.bin' 100000 bytes \d+ ms OK", count=50)
    t.summary = t.summary or f'fail={fails}'


def t14(t):
    c = client()
    data = os.urandom(1500)
    r = c.put('t14.bin', data, stop_after=2)
    t.check(r.ok and r.blocks == 2, f'WRQ t14.bin + 2 blocks {errs(r)}')
    last = pkt_data(3, data[2 * BLK:])
    c.send(last)
    a = c.recv(5)
    t.check(a == ('ACK', 3), f'final DATA -> {a} (this ACK is ignored)')
    c.send(last)
    a2 = c.recv(5)
    t.info(f'reply to resent final DATA: {a2}（期待 ERROR "No connection"）')
    t.check(a2 is not None and a2[0] == 'ERROR' and 'No connection' in a2[2], f'resent final DATA -> {a2}')
    save('t14.bin', data)
    t.logcheck(r"tftp put 't14\.bin' 1500 bytes \d+ ms OK")
    get_eq(t, c, 't14.bin', data)

    LOG.mark()      # 上の GET の OK 行と区別する
    g = c.get('t14.bin', stop_after=2)
    t.check(g.ok and g.blocks == 2, f'RRQ t14.bin + 2 ACKs, final DATA not ACKed {errs(g)}')
    t.info('listening 40 s ...')
    got = c.listen(40)
    d3 = [round(s, 1) for s, p in got if p[0] == 'DATA' and p[1] == 3]
    t.info(f'final DATA 3 received at {d3} s（1 回目 + 再送 {max(len(d3) - 1, 0)} 回、期待 5 回・約 11-16 s）')
    t.timings = {'get_final_retrans': max(len(d3) - 1, 0), 'get_last_packet_s': d3[-1] if d3 else None}
    t.check(len(d3) >= 1 and d3[-1] < 35, 'final block received and server stopped')
    t.logcheck(r"tftp get 't14\.bin' 1500 bytes .* OK")
    roundtrip(t, c, 't14_after.bin', os.urandom(2000))
    t.summary = t.summary or f'final-ACK lost: put->{a2[2] if a2 and a2[0] == "ERROR" else a2}, get retrans={t.timings["get_final_retrans"]}'


def t15(t):
    c = client()
    data = os.urandom(1 << 20)
    kib = 1024
    sp = {'put': [], 'get': []}
    for i in range(3):
        r, g = roundtrip(t, c, 't15.bin', data)
        sp['put'].append(kib / (r.ms / 1000))
        if g:
            sp['get'].append(kib / (g.ms / 1000))
    st = lambda v: {'min': round(min(v)), 'avg': round(sum(v) / len(v)), 'max': round(max(v))} if v else {}
    t.timings = {'put_kib_s': st(sp['put']), 'get_kib_s': st(sp['get'])}
    t.info(f'this client: PUT {st(sp["put"])} KiB/s, GET {st(sp["get"])} KiB/s')
    if not os.path.exists(TFTP_EXE):
        t.info(f'INFO {TFTP_EXE} がない（Windows の機能「TFTP クライアント」を有効にすると測れる）')
        return
    local = save('t15.bin', data)
    back = os.path.join(OUT, 't15_win_get.bin')
    if os.path.exists(back):
        # tftp.exe は受信ファイルを読み取り専用で作るため、前回の分が残っていると上書きできない
        os.chmod(back, 0o666)
        os.remove(back)
    for op, args in (('PUT', [local, 't15_win.bin']), ('GET', ['t15_win.bin', back])):
        t0 = time.perf_counter()
        p = subprocess.run([TFTP_EXE, '-i', HOST, op, *args], capture_output=True, text=True, errors='replace', timeout=300)
        s = time.perf_counter() - t0
        t.timings[f'tftp_exe_{op.lower()}_s'] = round(s, 2)
        t.check(p.returncode == 0, f'tftp.exe {op} 1 MiB: rc={p.returncode} {s:.2f} s ({kib / s:.0f} KiB/s) {p.stdout.strip()} {p.stderr.strip()}')
    if os.path.exists(back):
        with open(back, 'rb') as f:
            got = f.read()
        t.check(got == data, f'tftp.exe GET sha256 {sha(got)} {"match" if got == data else "MISMATCH"}')
    t.summary = t.summary or f'PUT avg {st(sp["put"]).get("avg")} KiB/s, GET avg {st(sp["get"]).get("avg")} KiB/s'


TESTS = {'T01': t01, 'T02': t02, 'T03': t03, 'T04': t04, 'T05': t05, 'T08': t08, 'T09': t09, 'T10': t10,
         'T11': t11, 'T12': t12, 'T13': t13, 'T14': t14, 'T15': t15}


# ---------------------------------------------------------------- 手動テスト T06 / T07
STATE = os.path.join(OUT, 'manual_state.json')


def load_state():
    with open(STATE, encoding='utf-8') as f:
        return json.load(f)


def read_local(path):
    with open(path, 'rb') as f:
        return f.read()


def t06_prepare(t):
    c = client()
    st = {'files': {}}
    for name, local, size in (('t06.bin', 't06_v1.bin', 200000), ('t07_a.bin', 't07_a.bin', 100000),
                              ('t07_b.bin', 't07_b.bin', 0)):
        data = os.urandom(size)
        put_ok(t, c, name, data)
        st['files'][name] = save(local, data)
    big = os.path.join(OUT, 't02_1048576.bin')
    if os.path.exists(big):
        g = c.get('t02_1048576.bin')
        if g.ok and g.data == read_local(big):
            st['files']['t02_1048576.bin'] = big
    t.info(f'state files: {list(st["files"])}')
    with open(STATE, 'w', encoding='utf-8') as f:
        json.dump(st, f, indent=1)
    t.summary = t.summary or 'prepared; next: t06 cut'


def t06_cut(t):
    st = load_state()
    st['uartlog_pos'] = os.path.getsize(LOG.path) if LOG.path and os.path.exists(LOG.path) else 0
    with open(STATE, 'w', encoding='utf-8') as f:
        json.dump(st, f, indent=1)
    c = client()
    v2 = os.urandom(4 << 20)
    save('t06_v2.bin', v2)

    def prog(n):
        if n % 256 == 0:
            print(f'   block {n} ({n * BLK >> 10} KiB)  >>> unplug the board power NOW / ボードの電源を今抜いてください <<<', flush=True)

    r = c.put('t06.bin', v2, progress=prog)
    if r.ok:
        t.check(False, 'transfer completed before power cut: t06.bin is now v2. rerun "t06 prepare"')
    else:
        t.info(f'transfer stopped at block {r.blocks}: {errs(r)}')
        t.info('次: ボードを再起動し、ブートログが --uartlog に出たら "t06 verify" を実行')
        t.summary = f'cut at block {r.blocks}'


def verify_files(t, c, st, names):
    for name in names:
        if name in st['files']:
            get_eq(t, c, name, read_local(st['files'][name]))


def t06_verify(t):
    st = load_state()
    c = client()
    g = c.get('t06.bin')
    v1 = read_local(st['files']['t06.bin'])
    v2p = os.path.join(OUT, 't06_v2.bin')
    what = 'v1 (old kept)' if g.data == v1 else 'v2 (new committed!)' if os.path.exists(v2p) and g.data == read_local(v2p) else 'unknown'
    t.check(g.ok and g.data == v1, f'GET t06.bin {len(g.data)} B = {what} {errs(g)}')
    t.logcheck(r'removed leftover \.tftp_tmp', timeout=1, pos=st.get('uartlog_pos', 0))
    verify_files(t, c, st, ['t07_a.bin', 't07_b.bin'])
    roundtrip(t, c, 't06_after.bin', os.urandom(5000))
    t.summary = t.summary or 'old version kept after power loss'


def t07_verify(t):
    st = load_state()
    verify_files(t, client(), st, ['t07_a.bin', 't07_b.bin', 't06.bin', 't02_1048576.bin'])
    t.summary = t.summary or 'files intact after power cycle'


MANUAL = {('t06', 'prepare'): t06_prepare, ('t06', 'cut'): t06_cut, ('t06', 'verify'): t06_verify,
          ('t07', 'verify'): t07_verify}


# ---------------------------------------------------------------- 実行
def run_one(tid, fn):
    print(f'== {tid} ==', flush=True)
    t = T(tid)
    try:
        fn(t)
    except Exception as e:
        t.check(False, f'exception: {e!r}')
        t.details.append(traceback.format_exc())
        traceback.print_exc()
    print(f'{tid} {t.result} {t.summary}', flush=True)
    return t


def finish(tests, json_name):
    print('\n' + '=' * 72)
    print(f'{"ID":<14}{"RESULT":<11}{"TIME s":>8}  DETAIL')
    for t in tests:
        d = t.as_dict()
        print(f'{d["id"]:<14}{d["result"]:<11}{d["elapsed_s"]:>8}  {d["summary"][:60]}')
    path = os.path.join(OUT, json_name)
    with open(path, 'w', encoding='utf-8') as f:
        json.dump({'host': HOST, 'uartlog': LOG.path, 'time': time.strftime('%Y-%m-%d %H:%M:%S'),
                   'results': [t.as_dict() for t in tests]}, f, ensure_ascii=False, indent=1)
    print(f'results: {path}')
    return 1 if any(t.fail for t in tests) else 0


def selftest():
    p = pkt_rq(WRQ, 'a.bin', 'octet', b'blksize\0' + b'1024\0')
    assert p == b'\0\x02a.bin\0octet\0blksize\x001024\0', p
    assert parse(p) == ('WRQ', b'a.bin', b'octet', [b'blksize', b'1024'])
    assert parse(pkt_rq(RRQ, '日本語.bin', 'OCTET')) == ('RRQ', '日本語.bin'.encode(), b'OCTET', [])
    assert parse(pkt_rq(RRQ, '', 'netascii')) == ('RRQ', b'', b'netascii', [])
    assert parse(pkt_data(65535, b'x' * 512)) == ('DATA', 65535, b'x' * 512)
    assert parse(pkt_data(1, b'')) == ('DATA', 1, b'')
    assert parse(pkt_ack(0)) == ('ACK', 0) and pkt_ack(258) == b'\0\x04\x01\x02'
    assert parse(pkt_error(1, 'Unable to open requested file.')) == ('ERROR', 1, 'Unable to open requested file.')
    assert parse(b'\0\x05\0\x02No connection\0') == ('ERROR', 2, 'No connection')
    assert parse(b'\0\x09zz')[0] == '?' and parse(b'\0')[0] == '?'
    assert count_ttl('Reply from 1.2.3.4: bytes=32 time<1ms TTL=255\n192.168.11.100 からの応答: ttl=64\nx\n') == 2
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, 'selftest_uart.log')
    with open(path, 'wb') as f:
        f.write(b"10:00:00.000\ttftp put 'x.bin' 1 bytes 5 ms OK\t[00]\n")
    log = UartLog(path)
    log.mark()
    assert log.wait('x.bin', 0.1) == [], 'line before marker must be ignored'
    with open(path, 'ab') as f:
        f.write(b"10:00:01.000\ttftp put 'x.bin' 2 bytes 5 ms OK\t[00]\n10:00:02.000\ttftp get 'x.bin' 2 by")
    assert log.wait(r"tftp put 'x\.bin' 2 bytes", 0.1) == ["tftp put 'x.bin' 2 bytes 5 ms OK"]
    assert log.wait('tftp get', 0.1) == [], 'incomplete line must be ignored'
    assert log.wait('x.bin', 0.1, count=1, pos=0) and len(log.wait('x.bin', 0.1, count=2, pos=0)) == 2
    os.remove(path)
    print('selftest PASS')
    return 0


def main():
    global HOST, LOG
    ap = argparse.ArgumentParser(description='EK-RX74M TFTP server board test')
    ap.add_argument('--host', default=HOST)
    ap.add_argument('--uartlog', help='board UART log file being appended by another process')
    sub = ap.add_subparsers(dest='cmd', required=True)
    r = sub.add_parser('run', help='run tests: T01 T02 ... or all')
    r.add_argument('ids', nargs='+')
    sub.add_parser('selftest', help='packet helper self-check (no network)')
    sub.add_parser('t06', help='manual power-loss test').add_argument('step', choices=['prepare', 'cut', 'verify'])
    sub.add_parser('t07', help='manual power-cycle check').add_argument('step', choices=['verify'])
    a = ap.parse_args()
    HOST, LOG = a.host, UartLog(a.uartlog)
    if a.cmd == 'selftest':
        return selftest()
    os.makedirs(OUT, exist_ok=True)
    if a.cmd == 'run':
        ids = list(TESTS) if [i.lower() for i in a.ids] == ['all'] else [i.upper() for i in a.ids]
        bad = [i for i in ids if i not in TESTS]
        if bad:
            ap.error(f'unknown test {bad}; choose from {list(TESTS)} or all')
        return finish([run_one(i, TESTS[i]) for i in ids], 'results.json')
    tid = f'{a.cmd.upper()}_{a.step}'
    return finish([run_one(tid, MANUAL[(a.cmd, a.step)])], f'results_{a.cmd}_{a.step}.json')


if __name__ == '__main__':
    sys.exit(main())
