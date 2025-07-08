
-- ==========================
-- SQL Test Suite: GROUP BY & Aggregation Errors
-- 24 erroneous queries (E‑1 … E‑11, W‑1 … W‑11)
-- Each query should raise a semantic error in standards‑compliant SQL engines.
-- ==========================  

/* ---------- Base table: grade ---------- */
CREATE TABLE grade (course CHAR(20), id INT, score FLOAT);
INSERT INTO grade VALUES ('DataStructure',1,95);
INSERT INTO grade VALUES ('DataStructure',2,93.5);
INSERT INTO grade VALUES ('DataStructure',3,94.5);
INSERT INTO grade VALUES ('ComputerNetworks',1,99);
INSERT INTO grade VALUES ('ComputerNetworks',2,88.5);
INSERT INTO grade VALUES ('ComputerNetworks',3,92.5);

-- E‑1  非聚集列 id/score 未在 GROUP BY
SELECT id, score FROM grade GROUP BY course;

-- W‑1  WHERE 子句含聚合
SELECT id, MAX(score) AS max_s FROM   grade WHERE  MAX(score) > 90 GROUP  BY id;


/* ---------- E‑2 / W‑2 : sales ---------- */
CREATE TABLE sales (region CHAR(10), pid INT, qty INT);
INSERT INTO sales VALUES ('APAC',1,10);
INSERT INTO sales VALUES ('APAC',2,12);
INSERT INTO sales VALUES ('EMEA',1,9);

-- E‑2  pid, qty 未在 GROUP BY
SELECT pid, qty FROM sales GROUP BY region;

-- E‑3  qty 未在 GROUP BY
SELECT region, qty, SUM(qty) FROM sales GROUP BY region;

-- W‑2 WHERE 聚合
SELECT region, SUM(qty) FROM sales WHERE  SUM(qty) > 20 GROUP  BY region;


/* ---------- E‑4 / E‑5 / W‑3 : emp ---------- */
CREATE TABLE emp (dept CHAR(10), id INT, salary FLOAT);
INSERT INTO emp VALUES ('HR',1,3500);
INSERT INTO emp VALUES ('HR',2,3700);
INSERT INTO emp VALUES ('ENG',3,7200);

-- E‑4  id 未在 GROUP BY
SELECT id, AVG(salary) FROM emp GROUP BY dept;

-- E‑5  聚合别名 a 进入 GROUP BY
SELECT dept AS d, AVG(salary) AS a FROM emp GROUP BY a;

-- W‑3 WHERE 聚合
SELECT dept, MIN(salary) FROM emp WHERE  MIN(salary) < 4000 GROUP  BY dept;


/* ---------- E‑6 / W‑4 : inv ---------- */
CREATE TABLE inv (wh CHAR(5), item CHAR(5), stock INT);
INSERT INTO inv VALUES ('W1','X',50);
INSERT INTO inv VALUES ('W1','Y',30);
INSERT INTO inv VALUES ('W2','X',40);

-- E‑6 item, stock 未在 GROUP BY
SELECT item, stock FROM inv GROUP BY wh;

-- W‑4 WHERE 聚合
SELECT wh, SUM(stock) FROM inv WHERE  SUM(stock) >= 80 GROUP  BY wh;


/* ---------- E‑7 / W‑5 : budget ---------- */
CREATE TABLE budget (y INT, q INT, amt FLOAT);
INSERT INTO budget VALUES (2025,1,100);
INSERT INTO budget VALUES (2025,2,150);
INSERT INTO budget VALUES (2026,1,120);

-- E‑7  q, amt 未在 GROUP BY
SELECT q, amt FROM budget GROUP BY y;

-- W‑5 WHERE 聚合
SELECT y, SUM(amt) FROM budget WHERE  SUM(amt) > 200 GROUP  BY y;


/* ---------- E‑8 : book ---------- */
CREATE TABLE book (genre CHAR(8), id INT, price FLOAT);
INSERT INTO book VALUES ('SciFi',1,30);
INSERT INTO book VALUES ('SciFi',2,28);
INSERT INTO book VALUES ('Art',3,45);

-- E‑8 id 未在 GROUP BY
SELECT genre, id, COUNT(*) FROM book GROUP BY genre;


/* ---------- E‑9 : vote ---------- */
CREATE TABLE vote (city CHAR(10), uid INT);
INSERT INTO vote VALUES ('Tokyo',1);
INSERT INTO vote VALUES ('Tokyo',2);
INSERT INTO vote VALUES ('Osaka',3);

-- E‑9 uid 未在 GROUP BY
SELECT uid, COUNT(*) FROM vote GROUP BY city;


/* ---------- E‑10 : uni ---------- */
CREATE TABLE uni (pk INT PRIMARY KEY, email CHAR(20) UNIQUE);
INSERT INTO uni VALUES (1,'a@x');
INSERT INTO uni VALUES (2,'b@x');

-- E‑10 email 未在 GROUP BY
SELECT email, COUNT(*) FROM uni GROUP BY pk;


/* ---------- E‑11 : enroll ---------- */
CREATE TABLE enroll (stu INT, cls INT, term CHAR(6));
INSERT INTO enroll VALUES (1,101,'S25');
INSERT INTO enroll VALUES (1,102,'S25');

-- E‑11 term, stu 未在 GROUP BY
SELECT term, stu FROM enroll GROUP BY cls;


/* ---------- W‑6 : grade3 ---------- */
CREATE TABLE grade3(id INT, sc FLOAT);
INSERT INTO grade2 VALUES (1,81);
INSERT INTO grade2 VALUES (1,86);

-- W‑6 WHERE 聚合
SELECT id FROM grade2 WHERE  AVG(sc) > 80 GROUP  BY id;


/* ---------- W‑7 : log ---------- */
CREATE TABLE log (day CHAR(8), hits INT);
INSERT INTO log VALUES ('20250701',5);
INSERT INTO log VALUES ('20250701',6);

-- W‑7 WHERE 聚合
SELECT day, MAX(hits) FROM log WHERE  MAX(hits) > 5 GROUP  BY day;


/* ---------- W‑8 : exam ---------- */
CREATE TABLE exam (cid INT, sid INT, mark INT);
INSERT INTO exam VALUES (1,1001,90);
INSERT INTO exam VALUES (1,1002,85);

-- W‑8 WHERE 聚合
SELECT cid, sid FROM exam WHERE  COUNT(*) > 1 GROUP  BY cid;


/* ---------- W‑9 : prod ---------- */
CREATE TABLE prod (cat CHAR(5), price INT);
INSERT INTO prod VALUES ('A',50);
INSERT INTO prod VALUES ('A',60);

-- W‑9 WHERE 聚合
SELECT cat, MAX(price) FROM prod WHERE  MAX(price) = 60 GROUP  BY cat;


/* ---------- W‑10 : temp ---------- */
CREATE TABLE temp (room INT, t FLOAT);
INSERT INTO temp VALUES (101,20.5);
INSERT INTO temp VALUES (101,21.0);

-- W‑10 WHERE 聚合
SELECT room FROM temp WHERE  AVG(t) < 22 GROUP  BY room;


/* ---------- W‑11 : survey ---------- */
CREATE TABLE survey (q CHAR(3), ans INT);
INSERT INTO survey VALUES ('Q1',1);
INSERT INTO survey VALUES ('Q1',0);

-- W‑11 WHERE 聚合
SELECT q FROM survey WHERE  SUM(ans) > 1 GROUP  BY q;

-- ==========================
-- END OF FILE
-- ==========================
