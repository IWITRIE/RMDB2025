-- 基本操作测试
CREATE TABLE students (id INT, name CHAR(20), age INT);
INSERT INTO students VALUES (1, 'Alice', 20);
INSERT INTO students VALUES (2, 'Bob', 22);
INSERT INTO students VALUES (3, 'Charlie', 19);
SELECT * FROM students;
SELECT name, age FROM students WHERE age > 20;
