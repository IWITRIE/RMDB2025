DROP TABLE student;
CREATE TABLE student(id INT, score FLOAT);
INSERT INTO student VALUES (1, 80);  

T1  开启第一个终端
BEGIN;    
UPDATE student SET score = 90 WHERE id = 1; 

T2 开启第二个终端

BEGIN;

转到第一个：
COMMIT;

转到第二个：
UPDATE student SET score = 95 WHERE id = 1; 
COMMIT;

转到第一个：

SELECT score FROM student ;

Crash 

SELECT score FROM student ;