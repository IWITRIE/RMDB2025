-- test8: 联合索引最左前缀匹配查询测试（单行 CREATE TABLE）

DROP TABLE A;
CREATE TABLE A (id int, name char(8), score float);

-- 插入数据（字段组合唯一，避免重复冲突）
INSERT INTO A VALUES (1, 'abcd', 99.0);
INSERT INTO A VALUES (2, 'abcd', 91.0);
INSERT INTO A VALUES (1, 'abce', 92.0);
INSERT INTO A VALUES (3, 'xyz', 60.0);
INSERT INTO A VALUES (4, 'abcd', 88.0);

-- 创建联合索引 (id, name, score)
CREATE INDEX A(id, name, score);

-- 查询 1：全字段完全匹配
SELECT * FROM A WHERE id = 1 AND name = 'abcd' AND score = 99.0;

-- 查询 2：最左前缀 + 范围（score > 90）
SELECT * FROM A WHERE id = 1 AND name = 'abcd' AND score > 90.0;

-- 查询 3：前缀两列匹配
SELECT * FROM A WHERE id = 1 AND name = 'abcd';

-- 查询 4：字段顺序乱序（应自动重排）
SELECT * FROM A WHERE name = 'abcd' AND id = 1;

-- 查询 5：最左单列匹配
SELECT * FROM A WHERE id = 1;

-- 查询 6：最左列范围查询
SELECT * FROM A WHERE id > 1;

-- 查询 7：中间列单独查询（不能使用索引）
SELECT * FROM A WHERE name = 'abcd';

-- 查询 8：末列单独查询（不能使用索引）
SELECT * FROM A WHERE score = 99.0;

-- 查询 9：中间 + 尾字段组合（无最左字段，应不使用索引）
SELECT * FROM A WHERE name = 'abcd' AND score = 99.0;
