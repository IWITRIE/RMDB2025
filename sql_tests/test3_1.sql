-- test10: 联合索引第一列匹配 + 非前缀列组合条件测试

DROP TABLE B;
CREATE TABLE B (age int, dept char(8), salary float);

-- 插入数据（age, dept, salary唯一组合）
INSERT INTO B VALUES (25, 'dev', 5000.0);
INSERT INTO B VALUES (30, 'dev', 7000.0);
INSERT INTO B VALUES (25, 'ops', 6000.0);
INSERT INTO B VALUES (35, 'hr', 8000.0);
INSERT INTO B VALUES (40, 'dev', 5500.0);

-- 创建联合索引 (age, dept, salary)
CREATE INDEX B(age, dept, salary);

-- 查询 1：仅 age 匹配
SELECT * FROM B WHERE age = 25;

-- 查询 2：age 匹配 + dept 范围（应使用索引）
SELECT * FROM B WHERE age = 25 AND dept > 'a';

-- 查询 3：age 匹配 + salary 精确匹配（应使用索引）
SELECT * FROM B WHERE age = 25 AND salary = 5000.0;

-- 查询 4：age 匹配 + dept 精确 + salary 范围（应使用索引）
SELECT * FROM B WHERE age = 25 AND dept = 'dev' AND salary > 4000.0;

-- 查询 5：字段顺序乱序，age 在后（应重排后使用索引）
SELECT * FROM B WHERE dept = 'dev' AND age = 30;

-- 查询 6：仅 dept 匹配（不能使用索引）
SELECT * FROM B WHERE dept = 'dev';

-- 查询 7：仅 salary 匹配（不能使用索引）
SELECT * FROM B WHERE salary = 8000.0;

-- 查询 8：dept + salary 匹配（跳过 age，不可用索引）
SELECT * FROM B WHERE dept = 'dev' AND salary = 7000.0;

-- 查询 9：age 范围 + 非索引字段过滤（应使用索引 + 再过滤）
SELECT * FROM B WHERE age >= 30 AND dept = 'dev';

-- 查询 10：age 匹配 + 非索引字段 salary 过滤（应使用索引 + 过滤）
SELECT * FROM B WHERE age = 40 AND salary < 6000.0;
