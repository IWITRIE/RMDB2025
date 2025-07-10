#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
concurrency_update_stress.py —— 强化版 Update 并发 & 冲突 & 回滚 验证
"""

import os, subprocess, threading, queue, time, signal, sys, textwrap

ROOT = os.path.abspath(os.path.dirname(__file__))
SERVER_BIN  = os.path.join(ROOT, "build",        "bin",    "rmdb")
CLIENT_BIN  = os.path.join(ROOT, "rmdb_client",  "build",  "rmdb_client")
PROMPT      = b"Rucbase> "         # CLI 提示符

# ---------- 通用交互辅助 ----------
def start_server():
    p = subprocess.Popen([SERVER_BIN, "test"],
                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    time.sleep(5)
    return p

def start_client():
    return subprocess.Popen([CLIENT_BIN],
                            stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, bufsize=0)

def read_reply(proc) -> str:
    data = bytearray()
    while True:
        ch = proc.stdout.read(1)
        if not ch: break
        data += ch
        if data.endswith(PROMPT): break
    return data[:-len(PROMPT)].decode("utf-8", "ignore").strip()

def send_sql(proc, sql: str) -> str:
    sql = sql.rstrip()
    if not sql.endswith(";"): sql += ";"
    sql += "\n"
    proc.stdin.write(sql.encode())
    proc.stdin.flush()
    return read_reply(proc)

# ---------- 线程封装 ----------
class ClientThread(threading.Thread):
    def __init__(self, tag):
        super().__init__(name=tag, daemon=True)
        self.proc  = start_client()
        self.tasks: "queue.Queue[str]" = queue.Queue()
        self.start()

    def run(self):
        while True:
            sql = self.tasks.get()
            if sql is None:
                self.tasks.task_done()
                break
            res = send_sql(self.proc, sql)
            print(f"[{self.name}] >>> {sql.strip()}")
            if res: print(f"[{self.name}] <<<\n{res}\n")
            self.tasks.task_done()

    def exec(self, sql: str): self.tasks.put(sql)
    def join_tasks(self):      self.tasks.join()
    def close(self):
        self.exec("exit;")
        self.join_tasks()
        self.tasks.put(None)
        self.join()
        self.proc.stdin.close(); self.proc.wait()

# ---------- 初始化 ----------
def init_table():
    batch = textwrap.dedent("""
        DROP TABLE concurrency_test;
        CREATE TABLE concurrency_test(id INT, name CHAR(8), score FLOAT);
        INSERT INTO concurrency_test VALUES
            (1,'Alice', 80.0),
            (2,'Bob',   90.0),
            (3,'Cathy', 85.0);
        exit;
    """)
    subprocess.run([CLIENT_BIN], input=batch.encode(), check=True)

# ---------- 主测试 ----------
def main():
    srv = start_server()
    print("🟢 server started")

    init_table();  print("✅ table ready\n")

    t1 = ClientThread("T1")
    t2 = ClientThread("T2")
    t3 = ClientThread("T3")

    # ------- Round-1：T1/T2 写不同行；T3 快照读取 -------
    t1.exec("BEGIN;")
    t2.exec("BEGIN;")
    t3.exec("BEGIN;")

    t1.exec("UPDATE concurrency_test SET score = score + 10 WHERE id = 1;")  # id1 -> 90
    t2.exec("UPDATE concurrency_test SET score = score + 20 WHERE id = 2;")  # id2 -> 110

    t3.exec("SELECT * FROM concurrency_test;")     # 快照：仍是 80 / 90 / 85

    # ------- Round-2：交叉写同一行制造写冲突 -------
    t1.exec("UPDATE concurrency_test SET score = score +  5 WHERE id = 2;")  # 等待 or 冲突
    t2.exec("UPDATE concurrency_test SET score = score + 15 WHERE id = 1;")  # 等待 or 冲突

    # ------- T2 故意回滚，T1 应被唤醒并能继续 -------
    t2.exec("ABORT;")

    # T1 继续操作另一行，保证批量更新逻辑覆盖多个版本链
    t1.exec("UPDATE concurrency_test SET score = score +  2.5 WHERE id < 3;")

    # T1 提交
    t1.exec("COMMIT;")

    # T3 再次读取，验证仍看不到 T1 成功提交的结果
    t3.exec("SELECT * FROM concurrency_test;")     # 快照不可见

    # T3 结束
    t3.exec("COMMIT;")

    # ------- 新事务全表扫描核对最终结果 -------
    t1.exec("BEGIN;")
    t1.exec("SELECT * FROM concurrency_test;")     # 期望：id1 = 107.5 , id2 = 110 , id3 = 85
    t1.exec("COMMIT;")

    # Wait & teardown
    t1.join_tasks(); t2.join_tasks(); t3.join_tasks()
    t1.close(); t2.close(); t3.close()
    srv.send_signal(signal.SIGINT); srv.wait()
    print("🟡 server stopped")

if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("Interrupted, exiting…", file=sys.stderr)
        sys.exit(130)
