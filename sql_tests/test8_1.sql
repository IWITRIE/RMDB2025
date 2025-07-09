-- ------------------------------------------------------------
-- AbortTest.sql  ——  并发写写冲突触发自动回滚 (Snapshot Isolation)
-- ------------------------------------------------------------

-- 0️⃣  建表并准备初始数据
DROP TABLE student;
CREATE TABLE student(id INT, score FLOAT);
INSERT INTO student VALUES (1, 80);           -- 初始版本  V0

-- ---------------- T1 ----------------
BEGIN;                                        -- ➊ 事务 T1 开始 (start_ts = ts0)
UPDATE student SET score = 90 WHERE id = 1;   -- 生成版本 V1 (in_progress, txn=T1)

-- ---------------- T2 ----------------
BEGIN;                                        -- ➋ 事务 T2 开始 (start_ts = ts0)
UPDATE student SET score = 95 WHERE id = 1;   -- ★ 应检测写写冲突 → 自动 abort
-- 期望系统输出类似:
--   Error: Write-Write conflict detected, transaction aborted
-- 并且 T2 被隐式回滚（无需显式 ROLLBACK; 若实现需手动，可取消注释）
-- ROLLBACK;

-- ---------------- 回到 T1 ----------
SELECT score FROM student WHERE id = 1;       -- ➌ 期望读到 90  (自己写的 in-progress 版本)
COMMIT;                                       -- ➍ T1 成功提交 (commit_ts = ts1)

-- ---------------- 最终检查 ----------
SELECT score FROM student WHERE id = 1;       -- ➎ 仍应为 90
