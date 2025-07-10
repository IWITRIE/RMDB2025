#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
complex_mvcc_test.py —— 综合测试 MVCC 的 Non-Repeatable Read 与 Lost Update
"""
import os
import subprocess
import threading
import queue
import time
import re

# ------- 配置 --------
ROOT       = os.getcwd()
SERVER_BIN = os.path.join(ROOT, "build", "bin", "rmdb")
CLIENT_BIN = os.path.join(ROOT, "rmdb_client", "build", "rmdb_client")
PROMPT     = b"Rucbase> "
TIMEOUT    = 5.0

# ------- 启动 / 交互 --------
def start_server():
    proc = subprocess.Popen(
        [SERVER_BIN, "test"], stdout=subprocess.PIPE, stderr=subprocess.STDOUT
    )
    time.sleep(4)
    return proc

class RMDBClient:
    def __init__(self):
        # 启动客户端进程
        self.proc = subprocess.Popen(
            [CLIENT_BIN], stdin=subprocess.PIPE,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT
        )
        self.out_q = queue.Queue()
        threading.Thread(target=self._reader, daemon=True).start()
        # 消耗启动时的初始提示符
        try:
            self.out_q.get(timeout=TIMEOUT)
        except queue.Empty:
            raise RuntimeError("初始化时未收到客户端提示符")

    def _reader(self):
        buf = b""
        while True:
            data = self.proc.stdout.read(1)
            if not data:
                break
            buf += data
            if buf.endswith(PROMPT):
                self.out_q.put(buf.decode(errors="ignore"))
                buf = b""

    def send(self, cmd):
        # 发送命令并等待响应终止符PROMPT
        self.proc.stdin.write(cmd.encode() + b"\n")
        self.proc.stdin.flush()
        try:
            return self.out_q.get(timeout=TIMEOUT)
        except queue.Empty:
            raise RuntimeError(f"No response for: {cmd}")

    def close(self):
        # 退出客户端并关闭进程
        try:
            self.send("exit")
        except Exception:
            pass
        self.proc.terminate()
        self.proc.wait()

# ------- 测试函数 --------
def test_non_repeatable_read(client):
    print("\n=== 测试: Non-Repeatable Read ===")
    client.send("DROP TABLE IF EXISTS demo1;")
    client.send("CREATE TABLE demo1(id INT PRIMARY KEY, balance INT);")
    client.send("INSERT INTO demo1 VALUES (1, 100);")

    evt1 = threading.Event()
    evt2 = threading.Event()
    results = {}

    def t1():
        client.send("BEGIN;")
        out1 = client.send("SELECT balance FROM demo1 WHERE id=1;")
        nums = re.findall(r"\d+", out1)
        if nums:
            results['r1'] = int(nums[-1])  # 取最后一个数字作为 balance
        else:
            print("DEBUG: Unable to parse first read output:\n", out1)
            raise RuntimeError("Failed to parse balance in first read")
        evt1.set()
        evt2.wait()
        out2 = client.send("SELECT balance FROM demo1 WHERE id=1;")
        nums2 = re.findall(r"\d+", out2)
        if nums2:
            results['r2'] = int(nums2[-1])
        else:
            print("DEBUG: Unable to parse second read output:\n", out2)
            raise RuntimeError("Failed to parse balance in second read")
        client.send("COMMIT;")

    def t2():
        evt1.wait()
        client.send("BEGIN;")
        client.send("UPDATE demo1 SET balance = balance + 50 WHERE id=1;")
        client.send("COMMIT;")
        evt2.set()

    th1 = threading.Thread(target=t1)
    th2 = threading.Thread(target=t2)
    th1.start(); th2.start()
    th1.join(); th2.join()

    print(f"第一次读取: {results['r1']}")
    print(f"第二次读取: {results['r2']}")
    if results['r1'] != results['r2']:
        print("[✘] 出现不可重复读")
    else:
        print("[✔] 未出现不可重复读")


def test_lost_update(client):
    print("\n=== 测试: Lost Update ===")
    client.send("DROP TABLE IF EXISTS demo2;")
    client.send("CREATE TABLE demo2(id INT PRIMARY KEY, balance INT);")
    client.send("INSERT INTO demo2 VALUES (1, 200);")

    evt3 = threading.Event()
    evt4 = threading.Event()
    results = {}

    def t3():
        client.send("BEGIN;")
        out3 = client.send("SELECT balance FROM demo2 WHERE id=1;")
        nums3 = re.findall(r"\d+", out3)
        if nums3:
            results['t3_start'] = int(nums3[-1])
        else:
            print("DEBUG: Unable to parse T3 start balance:\n", out3)
            raise RuntimeError("Failed to parse T3 start balance")
        evt3.set()
        evt4.wait()
        client.send("UPDATE demo2 SET balance = balance + 10 WHERE id=1;")
        commit3 = client.send("COMMIT;")
        results['t3_commit'] = commit3

    def t4():
        evt3.wait()
        client.send("BEGIN;")
        client.send("UPDATE demo2 SET balance = balance + 20 WHERE id=1;")
        commit4 = client.send("COMMIT;")
        results['t4_commit'] = commit4
        evt4.set()

    th3 = threading.Thread(target=t3)
    th4 = threading.Thread(target=t4)
    th3.start(); th4.start()
    th3.join(); th4.join()

    final_out = client.send("SELECT balance FROM demo2 WHERE id=1;")
    final_nums = re.findall(r"\d+", final_out)
    results['final_balance'] = int(final_nums[-1]) if final_nums else None

    print(f"T3 开始时余额: {results['t3_start']}")
    print(f"T4 提交结果: {results['t4_commit'].strip()}")
    print(f"T3 提交结果: {results['t3_commit'].strip()}")
    print(f"最终余额: {results['final_balance']}")

    if "Error" in results['t3_commit'] or "abort" in results['t3_commit'].lower():
        print("[✔] Lost Update 被正确检测并阻止 (T3 回滚)")
    else:
        print("[✘] Lost Update 未被阻止，出现丢失更新")

# ------- 主流程 --------
if __name__ == '__main__':
    server = start_server()
    client = RMDBClient()
    try:
        test_non_repeatable_read(client)
        test_lost_update(client)
    finally:
        client.close()
        server.terminate()
        server.wait()
