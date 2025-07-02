-- test8: 高级唯一索引行为测试

-- 基础建表
DROP TABLE employee;
CREATE TABLE employee (id int, name char(8), dept char(8));

-- 初始插入：确保 id 唯一
INSERT INTO employee VALUES (1, 'alice', 'hr');
INSERT INTO employee VALUES (2, 'bob', 'eng');
INSERT INTO employee VALUES (3, 'carol', 'hr');
INSERT INTO employee VALUES (4, 'david', 'ops');

-- 单字段唯一索引
CREATE INDEX employee(id);
SHOW INDEX FROM employee;

-- 单点查询 + 范围查询
SELECT * FROM employee WHERE id = 1;
SELECT * FROM employee WHERE id > 1 AND id < 4;

-- 测试唯一性：插入已有 id
INSERT INTO employee VALUES (1, 'xavier', 'ops');  -- ❌ 应报错

-- 更新：将 id=4 改为已存在的 id=2
UPDATE employee SET id = 2 WHERE id = 4;  -- ❌ 应报错（唯一性冲突）

-- 合法更新：id=4 -> id=5（不冲突）
UPDATE employee SET id = 5 WHERE id = 4;

-- 查询确认更新
SELECT * FROM employee WHERE id = 5;

-- 删除唯一索引并创建联合唯一索引
DROP INDEX employee(id);
CREATE INDEX employee(id, name);
SHOW INDEX FROM employee;

-- 插入合法 (id, name)
INSERT INTO employee VALUES (6, 'bob', 'eng');

-- 插入冲突 (id, name)
INSERT INTO employee VALUES (6, 'bob', 'sales');  -- ❌ 冲突于上条

-- 查询验证联合索引可用
SELECT * FROM employee WHERE id = 6;
SELECT * FROM employee WHERE id = 6 AND name = 'bob';
SELECT * FROM employee WHERE name = 'bob' AND id = 6;  -- 顺序不同，也应命中

-- 删除联合索引并展示
DROP INDEX employee(id, name);
SHOW INDEX FROM employee;

-- 创建 name 字段单列索引测试非唯一匹配
CREATE INDEX employee(name);
SELECT * FROM employee WHERE name = 'bob';

-- 更新 name 值为重复（非唯一索引可重复）
UPDATE employee SET name = 'bob' WHERE id = 5;

-- 查询 name='bob' 所有记录
SELECT * FROM employee WHERE name = 'bob';
