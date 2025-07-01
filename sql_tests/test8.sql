-- 1
-- 初始表数据

INSERT INTO student VALUES (1, 80);  -- 添加第一行

INSERT INTO student VALUES (2, 90);  -- 添加第二行


-- 事务 T1 开始

BEGIN;

SELECT * FROM student;

UPDATE student SET score=82 WHERE id=1;


-- 事务 T2 开始（T2 在 T1 未提交时启动）

BEGIN;

SELECT * FROM student;

UPDATE student SET score=95 WHERE id=2;

SELECT * FROM student WHERE id=2;

COMMIT;  -- 提交 T2


-- 回到 T1 继续

SELECT * FROM student;  -- T2 已提交，但T1由于快照隔离要求不能看见T2的提交修改

COMMIT;  -- 提交 T1


-- 最后查询

SELECT * FROM student;