-- 用例1：无索引 + commit
create table student (id int,name char(8),score float);
insert into student values (1, 'xiaohong', 90.0);

begin;
insert into student values (2, 'xiaoming', 99.0);
update student set score = 91.5 where id = 1;
commit;

select * from student;
drop table student;

-- 用例2：无索引 + abort
create table course (cid int,cname char(8),credit float);
insert into course values (101, 'math', 3.0);

begin;
insert into course values (102, 'english', 2.0);
delete from course where cid = 101;
abort;

select * from course;
drop table course;

-- 用例3：有索引 + 时间字段 + commit
create table orders (oid int,customer char(10),order_time timestamp);
create index idx_time on orders(order_time);

insert into orders values (1, 'alice', '2023-07-01 12:00:00');

begin;
insert into orders values (2, 'bob', '2023-07-02 13:30:00');
commit;

select * from orders;
drop table orders;

-- 用例4：有索引 + 时间字段 + abort
create table events (eid int,title char(20),event_time date);
create index idx_event_time on events(event_time);

insert into events values (1, 'meeting', '2025-06-30');

begin;
insert into events values (2, 'seminar', '2025-07-03');
update events set event_time = '2025-01-01' where eid = 1;
abort;

select * from events;
drop table events;


--HP
create table events (eid int,title char(20),event_time date);
create index idx_event_time on events(event_time);

insert into events values (1, 'meeting', '2025-06-30');
select * from events;
update events set event_time = '2025-01-01' where eid = 1;
select * from events;
delete from events where event_time = '2025-01-01';

insert into events values (1, 'meeting', '2025-06-30');
select * from events;
delete from events where event_time > '2025-01-01';
select * from events;   
drop table events;

create table orders (oid int,customer char(10),order_time timestamp);
create index idx_time on orders(order_time);
insert into orders values (1, 'alice', '2023-07-01 12:00:00');
select * from orders;
update orders set order_time = '2023-07-02 13:30:00' where oid = 1;
select * from orders;
delete from orders where order_time < '2023-07-01 12:00:00';
select * from orders;

insert into orders values (1, 'alice', '2023-07-01 12:00:00');
select * from orders;
delete from orders where order_time >= '2023-07-01 12:00:00';
select * from orders;

drop table orders;