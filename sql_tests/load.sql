-- DROP TABLE  warehouse;
-- DROP TABLE  customer;
-- DROP TABLE  history;
-- DROP TABLE  stock;
-- DROP TABLE  district;
-- DROP TABLE  item;
-- DROP TABLE  new_orders;
-- DROP TABLE  order_line;
-- DROP TABLE  orders;

CREATE TABLE warehouse (w_id INT, w_name CHAR(50), w_street_1 CHAR(50), w_street_2 CHAR(50), w_city CHAR(50), w_state CHAR(50), w_zip CHAR(20), w_tax FLOAT, w_ytd FLOAT);
CREATE TABLE customer (c_id INT, c_d_id INT, c_w_id INT, c_first CHAR(30), c_middle CHAR(2), c_last CHAR(25), c_street_1 CHAR(40), c_street_2 CHAR(40), c_city CHAR(40), c_state CHAR(4), c_zip CHAR(25), c_phone CHAR(20), c_since datetime, c_credit CHAR(4), c_credit_lim INT, c_discount FLOAT, c_balance FLOAT, c_ytd_payment FLOAT, c_payment_cnt INT, c_delivery_cnt INT, c_data CHAR(100));
CREATE TABLE history (h_c_id INT, h_c_d_id INT, h_c_w_id INT, h_d_id INT, h_w_id INT, h_date datetime, h_amount FLOAT, h_data CHAR(100));
CREATE TABLE stock (s_i_id INT, s_w_id INT, s_quantity INT, s_dist_01 CHAR(30), s_dist_02 CHAR(30), s_dist_03 CHAR(30), s_dist_04 CHAR(30), s_dist_05 CHAR(30), s_dist_06 CHAR(30), s_dist_07 CHAR(30), s_dist_08 CHAR(30), s_dist_09 CHAR(30), s_dist_10 CHAR(30), s_ytd FLOAT, s_order_cnt INT, s_remote_cnt INT, s_data CHAR(50));
CREATE TABLE district (d_id INT, d_w_id INT, d_name CHAR(30), d_street_1 CHAR(30), d_street_2 CHAR(30), d_city CHAR(30), d_state CHAR(2), d_zip CHAR(15), d_tax FLOAT, d_ytd FLOAT, d_next_o_id INT);
CREATE TABLE item (i_id INT, i_im_id INT, i_name CHAR(30), i_price FLOAT, i_data CHAR(50));
CREATE TABLE new_orders (no_o_id INT, no_d_id INT, no_w_id INT);
CREATE TABLE order_line (ol_o_id INT, ol_d_id INT, ol_w_id INT, ol_number INT, ol_i_id INT, ol_supply_W_id INT, ol_delivery_d datetime, ol_quantity INT, ol_amount FLOAT, ol_dist_info CHAR(50));
CREATE TABLE orders (o_id INT, o_d_id INT, o_w_id INT, o_c_id INT, o_entry_d datetime, o_carrier_id INT, o_ol_cnt INT, o_all_local INT);

load ../../src/test/performance_test/table_data/warehouse.csv into warehouse;
load ../../src/test/performance_test/table_data/customer.csv into customer;
load ../../src/test/performance_test/table_data/history.csv into history;
load ../../src/test/performance_test/table_data/stock.csv into stock;
load ../../src/test/performance_test/table_data/district.csv into district;
load ../../src/test/performance_test/table_data/item.csv into item;
load ../../src/test/performance_test/table_data/new_orders.csv into new_orders;
load ../../src/test/performance_test/table_data/order_line.csv into order_line;
load ../../src/test/performance_test/table_data/orders.csv into orders;

create index warehouse (w_id);
create index customer (c_id, c_d_id, c_w_id);
create index district (d_id, d_w_id);
create index stock (s_i_id, s_w_id);
create index item (i_id);
create index new_orders (no_o_id, no_d_id, no_w_id);
create index orders (o_id, o_d_id, o_w_id);
create index order_line (ol_o_id, ol_d_id, ol_w_id, ol_number);
create index history (h_c_id, h_c_d_id, h_c_w_id,h_d_id, h_w_id);


-- 用于决赛单步调试sql

-- 客户输⼊⼀笔新的订单交易，
-- c_id = 1
-- w_id = 1,d_id = 1
-- 对照当前数据库，每个仓库当前有3000个订单

select c_discount, c_last, c_credit, w_tax from customer, warehouse where w_id=1 and c_w_id=w_id and c_d_id=1 and c_id=1;

select d_next_o_id, d_tax from district where d_id=1 and d_w_id=1;

update district set d_next_o_id=3002 where d_id=1 and d_w_id=1;

insert into orders values(3001, 1, 1, 1, '2025-08-01 17:41:03', 3, 900, 1);

-- new_order_id = 3001, d_id = 1, w_id = 1

insert into new_orders values(3001, 1, 1);

-- i_id = 1
select i_price, i_name, i_data from item where i_id=1;

select s_quantity, s_data, s_dist_01, s_dist_02, s_dist_03, s_dist_04, s_dist_05, s_dist_06, s_dist_07, s_dist_08, s_dist_09, s_dist_10 from stock where s_i_id=1 and s_w_id = 1;

-- 订购5份

UPDATE stock SET s_quantity=44 where s_i_id = 1 and s_w_id = 1;

insert into order_line values (3001,1,1,1,1, 1, '2025-08-01 17:41:07', 5, 0.5, '9sdBcaMUmFtTDgsWOOu53Jjk');

-- h_amount = 0.5

update warehouse set w_ytd=w_ytd+0.5 where w_id=1;

select w_street_1, w_street_2, w_city, w_state, w_zip, w_name from warehouse where w_id=1;

update district set d_ytd=d_ytd+0.5 where d_w_id=1 and d_id=1;

select d_street_1, d_street_2, d_city, d_state, d_zip, d_name from district where d_w_id=1 and d_id=1;

select c_first, c_middle, c_last, c_street_1, c_street_2, c_city, c_state, c_zip, c_phone, c_credit, c_credit_lim, c_discount, c_balance, c_since from customer where c_w_id=1 and c_d_id=1 and c_id=1;

update customer set c_balance=11.0 where c_w_id=1 and c_d_id=1 and c_id=1;

insert into history values(3001, 1, 1, 1, 1, '2025-08-01 17:40:59', 10.5, 'XwT8nSbFmr4n5Mel0l54co0p');

-- 更新客户账户余额

update warehouse set w_ytd=w_ytd+0.5 where w_id=1;

select w_street_1, w_street_2, w_city, w_state, w_zip, w_name from warehouse where w_id=1;

update district set d_ytd=d_ytd+0.5 where d_w_id=1 and d_id=1;

select d_street_1, d_street_2, d_city, d_state, d_zip, d_name from district where d_w_id=1 and d_id=1;

select c_first, c_middle, c_last, c_street_1, c_street_2, c_city, c_state, c_zip, c_phone, c_credit, c_credit_lim, c_discount, c_balance, c_since from customer where c_w_id=1 and c_d_id=1 and c_id=1;

update customer set c_balance=11.5 where c_w_id=1 and c_d_id=1 and c_id=1;

insert into history values(3002, 1, 1, 1, 1, '2025-08-01 17:40:59', 11.5,'XwT8nSbFmr4n5Mel0l54co0p');

-- 发货

select min(no_o_id) as min_o_id from new_orders where no_d_id=1 and no_w_id=1;

delete from new_orders where no_o_id=2101 and no_d_id=1 and no_w_id=1;

select o_c_id from orders where o_id=3001 and o_d_id=1 and o_w_id=1;

update orders set o_carrier_id=4 where o_id=3001 and o_d_id=1 and o_w_id=1;

update order_line set ol_delivery_d='2025-08-02 17:41:03' where ol_o_id=3001 and ol_d_id=1 and ol_w_id=1;

select sum(ol_amount) as sum_amount from order_line where ol_o_id=3001 and ol_d_id=1;

update customer set c_balance=10.7, c_delivery_cnt=c_delivery_cnt+1 where c_id=1 and c_d_id=1 and c_w_id=1;

-- 查询客户最近的交易状态

select count(c_id) as count_c_id from customer where c_w_id=1 and c_d_id=1 and c_last='BARRBARRBARR';

select c_balance, c_first, c_middle, c_last from customer where c_w_id=1 and c_d_id=1 and c_last='BARRBARRBARR' order by c_fisrt;

/* 60%执行上述两条，40%执行下述一条 */

select c_balance, c_first, c_middle, c_last from customer where c_w_id=1 and c_d_id=1 and c_id=1;

select o_id, o_entry_d, o_carrier_id from orders where o_w_id=1 and o_d_id=1 and o_c_id=1 and o_id=3001;

select ol_i_id, ol_supply_w_id, ol_quantity, ol_amount, ol_delivery_d from order_line where ol_w_id=1 and ol_d_id=1 and ol_o_id=3001;

select d_next_o_id from district where d_id=1 and d_w_id=1;

select ol_i_id from order_line where ol_w_id=1 and ol_d_id=1 and ol_o_id<3002 and ol_o_id>=3000;

select count(*) as count_stock from stock where s_w_id=1 and s_i_id=1 and s_quantity<1;

-- 查询仓库库存状况

select d_next_o_id from district where d_id=1 and d_w_id=1;

select ol_i_id from order_line where ol_w_id=1 and ol_d_id=1 and ol_o_id<3002 and ol_o_id>=(3002-20);

select count(*) as count_stock from stock where s_w_id=1 and s_i_id=1 and s_quantity<1;
