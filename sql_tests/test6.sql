create table departments (dept_id int, dept_name char(20));

create table employees (emp_id int, emp_name char(20), dept_id int, salary int);

 

insert into departments values(1, 'HR');

insert into departments values(2, 'Engineering');

insert into departments values(3, 'Sales');

insert into departments values(4, 'Marketing');

 

insert into employees values(101, 'Alice', 1, 70000);

insert into employees values(102, 'Bob', 2, 80000);

insert into employees values(103, 'Charlie', 2, 90000); -- Engineering has two employees

insert into employees values(104, 'David', 1, 75000); -- HR has two employees

-- Sales (dept_id 3) and Marketing (dept_id 4) have no employees in this setup

select dept_id, dept_name from departments SEMI JOIN employees ON departments.dept_id = employees.dept_id;

select dept_id, dept_name from departments SEMI JOIN employees ON departments.dept_id = employees.dept_id;

create table projects (proj_id int, dept_id_assigned int);

-- projects 表为空

select dept_name from departments SEMI JOIN projects ON departments.dept_id = projects.dept_id_assigned;

 

insert into projects values(1001, 99); -- 插入一个与任何部门都无法匹配的项目

select dept_name from departments SEMI JOIN projects ON departments.dept_id = projects.dept_id_assigned;

select dept_name, emp_name from departments SEMI JOIN employees ON departments.dept_id = employees.dept_id;

create table empty_departments (dept_id int, dept_name char(20));

select dept_name from empty_departments SEMI JOIN employees ON empty_departments.dept_id = employees.dept_id;