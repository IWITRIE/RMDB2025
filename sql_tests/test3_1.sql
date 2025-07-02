-- test1
DROP TABLE warehouse;
CREATE TABLE warehouse (w_id int, name char(8));
CREATE INDEX warehouse(w_id);
INSERT INTO warehouse VALUES (1, 'aaaa');
INSERT INTO warehouse VALUES (2, 'bbbb');
INSERT INTO warehouse VALUES (10, 'cccc');
INSERT INTO warehouse VALUES (100, 'dddd');
INSERT INTO warehouse VALUES (0, 'eeee');
INSERT INTO warehouse VALUES (-5, 'ffff');
SELECT * FROM warehouse WHERE w_id > 1;
SELECT * FROM warehouse ;

-- test2
DROP INDEX warehouse(w_id);
CREATE INDEX warehouse(w_id,name);
SELECT * FROM warehouse WHERE w_id = 1;
SELECT * FROM warehouse WHERE w_id > 1;
SELECT * FROM warehouse ;