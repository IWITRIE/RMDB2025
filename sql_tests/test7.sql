create table student (id int, name char(8), score float);

insert into student values (1, 'xiaohong', 90.0);

begin;

insert into student values (2, 'xiaoming', 99.0);

delete from student where id = 2;

abort;

select * from student;


-- 创建表
create table student (id int, name char(8), score float);
create table log (op char(10), target_id int);

-- 初始插入
insert into student values (1, 'xiaohong', 90.0);
insert into student values (2, 'xiaoming', 95.5);
insert into student values (3, 'xiaolan', 87.0);

-- 验证基本查询
select * from student;

-- 事务测试 1：插入 + 回滚
begin;
insert into student values (4, 'xiaowang', 88.0);
insert into student values (5, 'xiaozhao', 92.0);
abort;

-- 事务测试 2：删除 + 回滚
begin;
delete from student where id = 2;
delete from student where id = 3;
abort;

-- 事务测试 3：更新 + 回滚
begin;
update student set score = 100.0 where id = 1;
insert into log values ('update', 1);
abort;

-- 事务测试 4：插入 + 提交（如支持 COMMIT）
begin;
insert into student values (6, 'xiaoli', 89.0);
-- commit; -- 如果系统支持可放开此句

-- 验证事务恢复后的表内容
select * from student;
select * from log;
