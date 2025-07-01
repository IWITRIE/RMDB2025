create table t1 (id int, num int);

begin;

insert into t1 values(1, 1);

commit;

begin;

insert into t1 values(2, 2);

crash // 系统接收到终止信号

...

重启系统

select * from t1;

 

带检查点的系统故障恢复：

create table t1 (id int, num int);

begin;

insert into t1 values(1, 1);

commit;

create static_checkpoint; // 创建静态检查点

begin;

insert into t1 values(2, 2);

crash // 系统接收到终止信号

...

重启系统

select * from t1;