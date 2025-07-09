#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
concurrency_test.py —— MVCC 并发 + 回滚 + 脏读验证
"""

import os
import subprocess
import threading
import queue
import time
import signal
import sys

ROOT = os.path.abspath(os.path.dirname(__file__))

SERVER_BIN = os.path.join(ROOT, "build", "bin", "rmdb")
CLIENT_BIN = os.path.join(ROOT, "rmdb_client", "build", "rmdb_client")

PROMPT = b"Rucbase> "        # 完整匹配提示符（带空格）


# ---------- 启动 / 交互工具 ----------
def start_server():
    """启动 RMDB 服务端进程"""
    proc = subprocess.Popen(
        [SERVER_BIN, "test"],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )
    time.sleep(5)          # 等待 server 初始化
    return proc


def start_client():
    """启动一个 CLI 客户端进程"""
    return subprocess.Popen(
        [CLIENT_BIN],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        bufsize=0,
    )


def read_reply(proc: subprocess.Popen) -> str:
    """
    从客户端 stdout 读取，直到出现下一行提示符。
    返回不包含 prompt 的输出内容（已去首尾空白）。
    """
    data = bytearray()
    while True:
        chunk = proc.stdout.read(1)
        if not chunk:                     # 进程结束
            break
        data += chunk
        if data.endswith(PROMPT):
            break
    # 去掉最后的 prompt
    return data[:-len(PROMPT)].decode("utf-8", errors="ignore").strip()


def send_sql(proc: subprocess.Popen, sql: str) -> str:
    """
    向客户端进程发送一条 SQL，阻塞等待回显并返回结果字符串。
    """
    sql = sql.strip()
    if not sql.endswith(";"):
        sql += ";"
    sql += "\n"
    proc.stdin.write(sql.encode())
    proc.stdin.flush()
    return read_reply(proc)


# ---------- 线程封装 ----------
class ClientThread(threading.Thread):
    """在独立线程中维护一个持久 CLI 连接"""

    def __init__(self, name: str):
        super().__init__(name=name, daemon=True)
        self.proc = start_client()
        self.tasks: "queue.Queue[str]" = queue.Queue()
        self.start()

    def run(self):
        while True:
            sql = self.tasks.get()
            if sql is None:                # poison-pill，退出线程
                self.tasks.task_done()
                break
            result = send_sql(self.proc, sql)
            print(f"[{self.name}] >>> {sql.strip()}")
            if result:
                print(f"[{self.name}] <<<\n{result}\n")
            self.tasks.task_done()

    def exec(self, sql: str):
        self.tasks.put(sql)

    def close(self):
        """发送退出命令并终止进程"""
        self.exec("exit;")
        self.tasks.join()                  # 等待 exit; 执行完
        self.tasks.put(None)               # 结束线程
        self.join()
        self.proc.stdin.close()
        self.proc.wait()


# ---------- 主流程 ----------
def init_data():
    """使用一次性客户端初始化表与数据"""
    batch = """
    DROP TABLE IF EXISTS concurrency_test;
    CREATE TABLE concurrency_test(id INT, name CHAR(8), score FLOAT);
    INSERT INTO concurrency_test VALUES (1,'xiaohong',90.0);
    INSERT INTO concurrency_test VALUES (2,'xiaoming',95.0);
    INSERT INTO concurrency_test VALUES (3,'zhanghua',88.5);
    exit;
    """
    subprocess.run([CLIENT_BIN], input=batch.encode(), check=True)


def main():
    server_proc = start_server()
    print("🟢 server started")

    init_data()
    print("✅ initial data ready")

    # 启动两个持久客户端
    t1 = ClientThread("T1")
    t2 = ClientThread("T2")

    # --- 交错执行 ---
    t1.exec("BEGIN;")                                                 # t1a
    t2.exec("BEGIN;")                                                 # t2a
    t1.exec("UPDATE concurrency_test SET score = 100.0 WHERE id=2;")  # t1b
    t2.exec("SELECT * FROM concurrency_test WHERE id=2;")             # t2b
    t1.exec("ABORT;")                                                 # t1c
    t1.exec("SELECT * FROM concurrency_test WHERE id=2;")             # t1d
    t2.exec("COMMIT;")                                                # t2c

    # 等所有 SQL 执行完
    t1.tasks.join()
    t2.tasks.join()

    # 关闭客户端并停止服务器
    t1.close()
    t2.close()
    server_proc.send_signal(signal.SIGINT)   # Ctrl+C 优雅退出
    server_proc.wait()
    print("🟡 server stopped")


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("Interrupted, exiting…", file=sys.stderr)
        sys.exit(130)
