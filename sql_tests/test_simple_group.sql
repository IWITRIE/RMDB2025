-- 简单的GROUP BY测试
drop table grade;
CREATE TABLE grade (id INT, score FLOAT);
INSERT INTO grade VALUES (1, 85.5);
INSERT INTO grade VALUES (1, 92.0);
INSERT INTO grade VALUES (2, 78.5);
INSERT INTO grade VALUES (2, 89.0);

-- 基本GROUP BY测试（无HAVING）
SELECT id, COUNT(*) as count FROM grade GROUP BY id;
