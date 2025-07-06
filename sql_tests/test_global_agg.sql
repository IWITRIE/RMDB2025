-- 测试全局聚合（无GROUP BY）
drop table grade;
CREATE TABLE grade (id INT, score FLOAT);
INSERT INTO grade VALUES (1, 85.5);
INSERT INTO grade VALUES (2, 78.5);

-- 全局聚合测试
SELECT COUNT(*) FROM grade;
