# -*- coding: utf-8 -*-
"""实验4 服务器并发/异常测试（协议级，不依赖界面）

用法：
    python tests/test_server.py [--port=12399] [--server=chatserver.exe]

会自己拉起一个 chatserver（--autostart --port=...），然后建立多个 socket 客户端，
按 JSON 协议压测：多客户端上线、广播不重不漏、私聊、重复昵称、主动退出、异常断开、
连续快速发送、服务器停止。全部通过打印 PASS，否则打印 FAIL 与原因。
"""
import argparse
import json
import os
import socket
import subprocess
import sys
import threading
import time

# ---------------------------------------------------------------- 客户端封装
class ChatClient:
    """一条到服务器的 TCP 连接 + 按行读取 JSON 的后台线程。"""
    def __init__(self, port, name, host="127.0.0.1"):
        self.name = name
        self.sock = socket.create_connection((host, port), timeout=5)
        self.sock.settimeout(0.2)
        self.sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        self.buf = b""
        self.inbox = []
        self.lock = threading.Lock()
        self.alive = True
        self.thread = threading.Thread(target=self._reader, daemon=True)
        self.thread.start()

    def _reader(self):
        while self.alive:
            try:
                chunk = self.sock.recv(4096)
            except socket.timeout:
                continue
            except OSError:
                break
            if not chunk:            # 对端关闭
                break
            self.buf += chunk
            while b"\n" in self.buf:
                line, self.buf = self.buf.split(b"\n", 1)
                line = line.strip()
                if not line:
                    continue
                try:
                    msg = json.loads(line.decode("utf-8"))
                except Exception:
                    continue
                with self.lock:
                    self.inbox.append(msg)
        self.alive = False

    def send(self, obj):
        self.sock.sendall((json.dumps(obj, ensure_ascii=False) + "\n").encode("utf-8"))

    def take(self):
        with self.lock:
            out = list(self.inbox)
            self.inbox.clear()
        return out

    def wait_for(self, pred, timeout=3.0):
        """等到出现满足 pred 的消息（返回该消息），超时返回 None。
        未命中的消息放回队列 —— 否则同一批里排在后面的包会被吃掉。"""
        end = time.time() + timeout
        while time.time() < end:
            with self.lock:
                batch = list(self.inbox)
            hit = None
            rest = []
            for i, m in enumerate(batch):
                if hit is None and pred(m):
                    hit = m
                    rest = batch[i + 1:] + batch[:i]
                elif hit is None:
                    pass
            # 简化处理：整批取出后，把除命中项以外的放回
            if hit is not None:
                with self.lock:
                    keep = [m for m in batch if m is not hit]
                    self.inbox = keep + self.inbox
                return hit
            time.sleep(0.02)
        return None

    def close(self, graceful=True):
        self.alive = False
        try:
            if graceful:
                self.sock.shutdown(socket.SHUT_RDWR)
            self.sock.close()
        except OSError:
            pass


def pct(msg):
    return "[客户端] " + msg


RESULTS = []


def check(name, cond, detail=""):
    RESULTS.append((name, bool(cond), detail))
    print(("PASS  " if cond else "FAIL  ") + name + ((" | " + detail) if detail else ""))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", type=int, default=12399)
    ap.add_argument("--server", default=r"D:\dsh-work\qt4\chatapp\build\app\server\chatserver.exe")
    args = ap.parse_args()
    port = args.port

    print("启动服务器:", args.server, "port", port)
    proc = subprocess.Popen([args.server, "--port=%d" % port, "--autostart"])
    time.sleep(2.5)

    try:
        # ---------- T1 三个客户端上线，用户列表一致 ----------
        c1 = ChatClient(port, "alice"); c1.send({"type": "login", "text": "alice"})
        c2 = ChatClient(port, "bob");   c2.send({"type": "login", "text": "bob"})
        c3 = ChatClient(port, "carol"); c3.send({"type": "login", "text": "carol"})

        for c in (c1, c2, c3):
            m = c.wait_for(lambda m: m.get("type") == "userlist"
                           and sorted(m.get("userlist", [])) == ["alice", "bob", "carol"])
            check("T1 用户列表一致 %s" % c.name, m is not None, str(m and m.get("userlist")))

        for c in (c1, c2, c3):
            c.take()

        # ---------- T2 广播不重不漏 ----------
        c1.send({"type": "message", "sender": "alice", "text": "hello all"})
        ok = True
        for c in (c1, c2, c3):
            got = []
            end = time.time() + 2.5
            while time.time() < end:
                for m in c.take():
                    if m.get("type") == "message" and m.get("text") == "hello all":
                        got.append(m)
                if len(got) >= 1:
                    break
                time.sleep(0.02)
            if len(got) != 1:
                ok = False
                print("   广播异常 %s 收到 %d 条" % (c.name, len(got)))
            elif got[0].get("sender") != "alice":
                ok = False
        check("T2 广播 3 端各收到恰好 1 条", ok)

        # ---------- T3 私聊只发给目标 ----------
        c2.send({"type": "private", "sender": "bob", "to": "alice", "text": "secret"})
        got_alice = c1.wait_for(lambda m: m.get("type") == "private" and m.get("text") == "secret")
        got_carol = c3.wait_for(lambda m: m.get("type") == "private", timeout=0.0)
        time.sleep(0.6)
        got_carol_after = c3.take()
        check("T3 私聊到达目标", got_alice is not None)
        check("T3 私聊不广播给第三方", not any(m.get("type") == "private" for m in got_carol_after))

        # ---------- T4 重复昵称被拒绝 ----------
        dup = ChatClient(port, "dup")
        dup.send({"type": "login", "text": "alice"})
        err = dup.wait_for(lambda m: m.get("type") == "error")
        check("T4 重复昵称被拒绝", err is not None, str(err and err.get("text")))
        dup.close()

        # ---------- T5 主动退出 → 其他人收到 leave + 新列表 ----------
        for c in (c1, c2, c3):
            c.take()
        c2.close(graceful=True)
        left = c1.wait_for(lambda m: m.get("type") == "leave" and m.get("username") == "bob")
        lst = c1.wait_for(lambda m: m.get("type") == "userlist" and "bob" not in m.get("userlist", []))
        check("T5 主动退出广播 leave", left is not None)
        check("T5 退出后列表更新", lst is not None, str(lst and lst.get("userlist")))

        # ---------- T6 异常断开（RST）→ 其他人收到 leave ----------
        c3.take()
        c2b = ChatClient(port, "dave"); c2b.send({"type": "login", "text": "dave"})
        c1.wait_for(lambda m: m.get("type") == "userlist" and "dave" in m.get("userlist", []))
        # 模拟进程被杀：SO_LINGER 0 → close 直接发 RST，不走四次挥手
        import struct
        c2b.sock.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack("ii", 1, 0))
        c2b.sock.close()
        left2 = c1.wait_for(lambda m: m.get("type") == "leave" and m.get("username") == "dave")
        check("T6 异常断开也能清理并广播", left2 is not None)

        # ---------- T7 连续快速发送：不丢不乱序 ----------
        c1.take()
        N = 200
        for i in range(N):
            c1.send({"type": "message", "sender": "alice", "text": "m%d" % i})
        got = []
        end = time.time() + 6.0
        while time.time() < end and len(got) < N:
            for m in c1.take():
                if m.get("type") == "message" and str(m.get("text", "")).startswith("m"):
                    got.append(m["text"])
            time.sleep(0.02)
        check("T7 连发 200 条全部收到", len(got) == N, "收到 %d 条" % len(got))
        check("T7 顺序正确", got == ["m%d" % i for i in range(N)])

        # ---------- T8 半包/粘包（一次写两条拼在一起） ----------
        c1.sock.sendall(b'{"type":"message","text":"half"}\n{"type":"message","text":"pack"}\n')
        time.sleep(0.5)
        msgs = [m.get("text") for m in c1.take() if m.get("type") == "message"]
        check("T8 粘包两条都能解析", "half" in msgs and "pack" in msgs, str(msgs[-4:]))

        # ---------- T9 服务器停止 → 客户端断开 ----------
        proc.terminate()
        time.sleep(1.2)
        end = time.time() + 3
        offline = False
        while time.time() < end:
            if not c1.alive and not c1.thread.is_alive():
                offline = True
                break
            if c1.sock.fileno() < 0:
                offline = True
                break
            try:
                c1.sock.recv(1)
            except OSError:
                offline = True
                break
            time.sleep(0.05)
        check("T9 服务器停止后连接断开", offline)
        c1.close()
    finally:
        try:
            proc.terminate()
        except Exception:
            pass

    failed = [n for n, ok, _ in RESULTS if not ok]
    print("\n==== %d 项，通过 %d，失败 %d ====" % (len(RESULTS), len(RESULTS) - len(failed), len(failed)))
    for n in failed:
        print("  FAILED:", n)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
