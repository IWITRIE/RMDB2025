-- 测试无聚合函数的查询
drop table grade;
CREATE TABLE grade (id INT, score FLOAT);
INSERT INTO grade VALUES (1, 85.5);
INSERT INTO grade VALUES (2, 78.5);

-- 简单查询（无GROUP BY，无聚合）
SELECT id, score FROM grade;
