-- test11_fixed: 索引唯一性修复 + 多索引 + 多条件查询验证

DROP TABLE employee;
CREATE TABLE employee (age int, dept char(8), salary float);

-- 插入数据（确保 age + dept 唯一，无重复索引键）
INSERT INTO employee VALUES (25, 'dev', 5000.0);
INSERT INTO employee VALUES (26, 'dev', 5200.0);
INSERT INTO employee VALUES (27, 'dev', 5400.0);
INSERT INTO employee VALUES (28, 'hr', 5300.0);
INSERT INTO employee VALUES (29, 'hr', 5800.0);
INSERT INTO employee VALUES (30, 'ops', 5900.0);
INSERT INTO employee VALUES (31, 'ops', 5950.0);
INSERT INTO employee VALUES (32, 'dev', 6000.0);
INSERT INTO employee VALUES (33, 'hr', 6100.0);
INSERT INTO employee VALUES (34, 'ops', 6200.0);
INSERT INTO employee VALUES (35, 'dev', 6300.0);
INSERT INTO employee VALUES (36, 'hr', 6500.0);
INSERT INTO employee VALUES (37, 'ops', 6600.0);
INSERT INTO employee VALUES (38, 'dev', 6800.0);
INSERT INTO employee VALUES (39, 'hr', 7000.0);
INSERT INTO employee VALUES (40, 'ops', 7100.0);
INSERT INTO employee VALUES (41, 'dev', 7200.0);
INSERT INTO employee VALUES (42, 'hr', 7300.0);
INSERT INTO employee VALUES (43, 'ops', 7400.0);
INSERT INTO employee VALUES (44, 'dev', 8000.0);

-- 创建联合索引与辅助索引
CREATE INDEX employee(age, dept, salary);
CREATE INDEX employee(dept, age);
CREATE INDEX employee(salary);

-- 查询 1：完全匹配联合索引
SELECT * FROM employee WHERE age = 25 AND dept = 'dev' AND salary = 5000.0;

-- 查询 2：前缀两列匹配
SELECT * FROM employee WHERE age = 25 AND dept = 'dev';

-- 查询 3：最左单列匹配
SELECT * FROM employee WHERE age = 25;

-- 查询 4：age + salary（跳过中列，应回表）
SELECT * FROM employee WHERE age = 26 AND salary > 5000.0;

-- 查询 5：字段乱序（应重排）
SELECT * FROM employee WHERE salary = 5400.0 AND dept = 'dev' AND age = 27;

-- 查询 6：age 范围 + dept 精确
SELECT * FROM employee WHERE age > 30 AND dept = 'hr';

-- 查询 7：只匹配 dept，走 (dept, age) 索引
SELECT * FROM employee WHERE dept = 'hr';

-- 查询 8：dept + age 范围（(dept, age)索引测试）
SELECT * FROM employee WHERE dept = 'ops' AND age > 30;

-- 查询 9：只匹配 salary（走单列索引）
SELECT * FROM employee WHERE salary >= 7000.0 AND salary < 7500.0;

-- 查询 10：非最左字段组合（不应命中索引）
SELECT * FROM employee WHERE salary = 8000.0 AND dept = 'dev';

-- 查询 11：全表扫描验证
SELECT * FROM employee;

-- 查询 12：age 精确 + 非索引字段组合过滤
SELECT * FROM employee WHERE age = 35 AND salary < 7000.0;
