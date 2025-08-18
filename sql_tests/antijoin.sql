create table departments(dept_id int, dept_name char(20));

create table employees(emp_id int, emp_name char(20), dept_id int, salary int);

insert into departments values(1, 'HR');
insert into departments values(2, 'Engineering');
insert into departments values(3, 'Sales');
insert into departments values(4, 'Marketing');

insert into employeee values(101,'Alice',1,70000);
insert into employeee values(102,'Bob',2,80000);
insert into employeee values(103,'Charlie',2,90000);
insert into employeee values(104,'David',1,75000);

select dept_id,dept_name from.departments ANTI JOIN empolyees ON departments.dept_id = empolyees.dept_id;

