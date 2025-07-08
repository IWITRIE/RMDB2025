create table t1 (id int, num int);

begin;

insert into t1 values(1, 1);

commit;

begin;

insert into t1 values(2, 2);

crash 

...

重启系统

select * from t1;

 

带检查点的系统故障恢复：

create table t1 (id int, num int);
begin;
insert into t1 values(1, 1);
commit;
create static_checkpoint; 
begin;
insert into t1 values(2, 2);

crash

...
重启系统

select * from t1;