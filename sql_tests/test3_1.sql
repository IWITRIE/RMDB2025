-- -- test1
-- DROP TABLE warehouse;
-- CREATE TABLE warehouse (w_id int, name char(8));
-- CREATE INDEX warehouse(w_id);
-- INSERT INTO warehouse VALUES (1, 'aaaa');
-- INSERT INTO warehouse VALUES (2, 'bbbb');
-- INSERT INTO warehouse VALUES (10, 'cccc');
-- INSERT INTO warehouse VALUES (100, 'dddd');
-- INSERT INTO warehouse VALUES (0, 'eeee');
-- INSERT INTO warehouse VALUES (-5, 'ffff');
-- SELECT * FROM warehouse WHERE w_id > 1;
-- SELECT * FROM warehouse ;

-- -- test2
-- DROP INDEX warehouse(w_id);
-- CREATE INDEX warehouse(w_id,name);
-- SELECT * FROM warehouse WHERE w_id = 1;
-- SELECT * FROM warehouse WHERE w_id > 1;
-- SELECT * FROM warehouse ;

-- -- test3
-- DROP TABLE warehouse;
-- CREATE TABLE warehouse (w_id int, name char(8));
-- CREATE INDEX warehouse(w_id);

-- INSERT INTO warehouse VALUES (1, 'aaaa');
-- INSERT INTO warehouse VALUES (2, 'bbbb');
-- INSERT INTO warehouse VALUES (10, 'cccc');
-- INSERT INTO warehouse VALUES (100, 'dddd');
-- INSERT INTO warehouse VALUES (0, 'eeee');
-- INSERT INTO warehouse VALUES (-5, 'ffff');
-- INSERT INTO warehouse VALUES (2147483647, 'gggg');
-- INSERT INTO warehouse VALUES (-2147483648, 'hhhh');
-- INSERT INTO warehouse VALUES (100, 'jjjj');


-- SELECT * FROM warehouse WHERE w_id = 100;
-- SELECT * FROM warehouse WHERE w_id > 1;
-- SELECT * FROM warehouse WHERE w_id < 0;
-- SELECT * FROM warehouse WHERE w_id IS NULL;
-- SELECT * FROM warehouse;

-- -- test2
-- DROP INDEX warehouse(w_id);
-- CREATE INDEX warehouse(w_id, name);

-- SELECT * FROM warehouse WHERE w_id = 100 AND name = 'dddd';
-- SELECT * FROM warehouse WHERE w_id = 100;
-- SELECT * FROM warehouse WHERE name = 'dddd';
-- SELECT * FROM warehouse WHERE w_id > 0 AND name < 'ffff';
-- SELECT * FROM warehouse;

-- test4
-- test5: 多索引 + 删除更新测试
DROP TABLE warehouse;
CREATE TABLE warehouse (w_id int, name char(8), region char(8));

-- 三列联合索引
CREATE INDEX warehouse(w_id, name, region);

INSERT INTO warehouse VALUES (1, 'aaaa', 'east');
INSERT INTO warehouse VALUES (2, 'bbbb', 'west');
INSERT INTO warehouse VALUES (1, 'aaaa', 'north');
INSERT INTO warehouse VALUES (10, 'cccc', 'south');
INSERT INTO warehouse VALUES (10, 'cccc', 'east');
INSERT INTO warehouse VALUES (100, 'dddd', 'east');
INSERT INTO warehouse VALUES (100, 'dddd', 'west');
INSERT INTO warehouse VALUES (0, 'eeee', 'south');
INSERT INTO warehouse VALUES (-5, 'ffff', 'north');
INSERT INTO warehouse VALUES (2147483647, 'gggg', 'east');
INSERT INTO warehouse VALUES (-2147483648, 'hhhh', 'west');
INSERT INTO warehouse VALUES (100, 'dddd', 'north');

-- 查询验证前置
SELECT * FROM warehouse WHERE w_id = 100 AND name = 'dddd';

-- 删除测试：删除一条具体记录
DELETE FROM warehouse WHERE w_id = 100 AND name = 'dddd' AND region = 'east';
SELECT * FROM warehouse WHERE w_id = 100 AND name = 'dddd';

-- 更新测试：修改 name 和 region 字段（被索引字段）
UPDATE warehouse SET name = 'zzzz' WHERE w_id = 100 AND region = 'west';
SELECT * FROM warehouse WHERE w_id = 100 AND name = 'zzzz';

-- 新增联合索引：交换字段顺序，测试是否可并存
CREATE INDEX warehouse(region, name);
SELECT * FROM warehouse WHERE region = 'south' AND name = 'eeee';

-- 删除索引并重建
DROP INDEX warehouse(w_id, name, region);
CREATE INDEX warehouse(w_id, region);

-- 查询验证索引是否更新成功
SELECT * FROM warehouse WHERE w_id = 10 AND region = 'east';

-- 全量数据检查
SELECT * FROM warehouse;

