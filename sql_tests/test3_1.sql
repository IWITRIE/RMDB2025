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
-- DROP TABLE warehouse;
-- CREATE TABLE warehouse (w_id int, name char(8), region char(8));

-- -- 三列联合索引
-- CREATE INDEX warehouse(w_id, name, region);

-- INSERT INTO warehouse VALUES (1, 'aaaa', 'east');
-- INSERT INTO warehouse VALUES (2, 'bbbb', 'west');
-- INSERT INTO warehouse VALUES (1, 'aaaa', 'north');
-- INSERT INTO warehouse VALUES (10, 'cccc', 'south');
-- INSERT INTO warehouse VALUES (10, 'cccc', 'east');
-- INSERT INTO warehouse VALUES (100, 'dddd', 'east');
-- INSERT INTO warehouse VALUES (100, 'dddd', 'west');
-- INSERT INTO warehouse VALUES (0, 'eeee', 'south');
-- INSERT INTO warehouse VALUES (-5, 'ffff', 'north');
-- INSERT INTO warehouse VALUES (2147483647, 'gggg', 'east');
-- INSERT INTO warehouse VALUES (-2147483648, 'hhhh', 'west');
-- INSERT INTO warehouse VALUES (100, 'dddd', 'north');

-- -- 查询验证前置
-- SELECT * FROM warehouse WHERE w_id = 100 AND name = 'dddd';

-- -- 删除测试：删除一条具体记录
-- DELETE FROM warehouse WHERE w_id = 100 AND name = 'dddd' AND region = 'east';
-- SELECT * FROM warehouse WHERE w_id = 100 AND name = 'dddd';

-- -- 更新测试：修改 name 和 region 字段（被索引字段）
-- UPDATE warehouse SET name = 'zzzz' WHERE w_id = 100 AND region = 'west';
-- SELECT * FROM warehouse WHERE w_id = 100 AND name = 'zzzz';

-- -- 新增联合索引：交换字段顺序，测试是否可并存
-- CREATE INDEX warehouse(region, name);
-- SELECT * FROM warehouse WHERE region = 'south' AND name = 'eeee';

-- -- 删除索引并重建
-- DROP INDEX warehouse(w_id, name, region);
-- CREATE INDEX warehouse(w_id, region);

-- -- 查询验证索引是否更新成功
-- SELECT * FROM warehouse WHERE w_id = 10 AND region = 'east';

-- -- 全量数据检查
-- SELECT * FROM warehouse;

-- test7: 多联合索引 + 删除/更新/重建（无排序聚合）
DROP TABLE warehouse;
CREATE TABLE warehouse (w_id int, name char(8), region char(8));

-- 建立多个联合索引
CREATE INDEX warehouse(w_id, name);
CREATE INDEX warehouse(name, region);
CREATE INDEX warehouse(region, w_id);

-- 插入多样化数据（含重复、极值）
INSERT INTO warehouse VALUES (1, 'aaa', 'east');
INSERT INTO warehouse VALUES (2, 'bbb', 'west');
INSERT INTO warehouse VALUES (1, 'aaa', 'north');
INSERT INTO warehouse VALUES (2, 'aaa', 'south');
INSERT INTO warehouse VALUES (100, 'ccc', 'south');
INSERT INTO warehouse VALUES (10, 'ddd', 'east');
INSERT INTO warehouse VALUES (100, 'ccc', 'east');
INSERT INTO warehouse VALUES (100, 'ccc', 'west');
INSERT INTO warehouse VALUES (0, 'eee', 'east');
INSERT INTO warehouse VALUES (100, 'eee', 'west');
INSERT INTO warehouse VALUES (-2147483648, 'fff', 'north');
INSERT INTO warehouse VALUES (2147483647, 'ggg', 'south');

-- 索引匹配测试
SELECT * FROM warehouse WHERE w_id = 100 AND name = 'ccc';
SELECT * FROM warehouse WHERE name = 'ccc' AND region = 'east';
SELECT * FROM warehouse WHERE region = 'east' AND w_id = 10;

-- 仅部分字段匹配（索引首列）
SELECT * FROM warehouse WHERE w_id = 100;
SELECT * FROM warehouse WHERE name = 'ccc';
SELECT * FROM warehouse WHERE region = 'south';

-- 多值相同字段验证
SELECT * FROM warehouse WHERE name = 'aaa';

-- 更新测试（修改 name）
UPDATE warehouse SET name = 'zzz' WHERE w_id = 100 AND name = 'ccc' AND region = 'west';
SELECT * FROM warehouse WHERE name = 'zzz';

-- 删除测试（使用 name + region）
DELETE FROM warehouse WHERE name = 'aaa' AND region = 'south';
SELECT * FROM warehouse WHERE name = 'aaa';

-- 删除 + 重建索引
DROP INDEX warehouse(region, w_id);
CREATE INDEX warehouse(region, name);
SELECT * FROM warehouse WHERE region = 'east' AND name = 'ddd';

-- 最终全表验证
SELECT * FROM warehouse;
