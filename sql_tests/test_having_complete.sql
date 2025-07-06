
drop table grade;
-- 创建测试表
CREATE TABLE grade (id INT,course char(20),score FLOAT);

-- 插入测试数据
INSERT INTO grade VALUES (1, 'Math', 85.5);
INSERT INTO grade VALUES (1, 'Physics', 92.0);
INSERT INTO grade VALUES (1, 'Chemistry', 78.5);
INSERT INTO grade VALUES (1, 'Biology', 88.0);
INSERT INTO grade VALUES (2, 'Math', 95.5);
INSERT INTO grade VALUES (2, 'Physics', 89.0);
INSERT INTO grade VALUES (3, 'Math', 76.0);
INSERT INTO grade VALUES (3, 'Physics', 82.5);
INSERT INTO grade VALUES (3, 'Chemistry', 91.0);
INSERT INTO grade VALUES (4, 'Math', 88.5);

-- 测试1: COUNT(*) 在HAVING中但不在SELECT中（之前失败的案例）
SELECT id, MAX(score) as max_score FROM grade GROUP BY id HAVING COUNT(*) > 3;

-- 测试2: 多个聚合函数在HAVING中（之前失败的案例）
SELECT id, MAX(score) as max_score, MIN(score) as min_score FROM grade GROUP BY id HAVING COUNT(*) > 1 AND MIN(score) > 80;

-- 测试3: HAVING中使用不在SELECT中的聚合函数
SELECT id FROM grade GROUP BY id HAVING AVG(score) > 85;

-- 测试4: HAVING中使用SUM
SELECT id, COUNT(*) as count FROM grade GROUP BY id HAVING SUM(score) > 250;

-- 测试5: 复杂的HAVING条件
SELECT id, AVG(score) as avg_score FROM grade GROUP BY id HAVING MAX(score) > 90 AND MIN(score) < 80;

-- 测试6: 验证现有功能仍然工作
SELECT id, COUNT(*) as count, AVG(score) as avg_score FROM grade GROUP BY id;

-- 测试7: 全局聚合（无GROUP BY）的HAVING
SELECT COUNT(*) as total_count, AVG(score) as overall_avg FROM grade HAVING COUNT(*) > 5;
