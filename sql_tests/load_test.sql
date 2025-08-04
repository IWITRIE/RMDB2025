DROP TABLE  warehouse;
DROP TABLE  customer;
DROP TABLE  history;
DROP TABLE  stock;
DROP TABLE  district;
DROP TABLE  item;
DROP TABLE  new_orders;
DROP TABLE  order_line;
DROP TABLE  orders;

CREATE TABLE warehouse (w_id INT,w_name CHAR(50),w_street_1 CHAR(50),w_street_2 CHAR(50),w_city CHAR(50),w_state CHAR(50),w_zip CHAR(20),w_tax FLOAT,w_ytd FLOAT);
--
load ../../src/test/performance_test/table_data/warehouse.csv into warehouse;


CREATE TABLE customer (c_id INT, c_d_id INT, c_w_id INT, c_first CHAR(30), c_middle CHAR(2), c_last CHAR(25), c_street_1 CHAR(40), c_street_2 CHAR(40), c_city CHAR(40), c_state CHAR(4), c_zip CHAR(25), c_phone CHAR(20), c_since datetime, c_credit CHAR(4), c_credit_lim INT, c_discount FLOAT, c_balance FLOAT, c_ytd_payment FLOAT, c_payment_cnt INT, c_delivery_cnt INT, c_data CHAR(100));
--
load ../../src/test/performance_test/table_data/customer.csv into customer;


CREATE TABLE history (h_c_id int, h_c_d_id int,h_c_w_id int,h_d_id int, h_w_id int,h_date datetime,h_amount float,h_data char(100));
--
load  ../../src/test/performance_test/table_data/history.csv into history;


CREATE TABLE stock (s_i_id int,s_w_id int,s_quantity int,s_dist_01 CHAR(30),s_dist_02 CHAR(30),s_dist_03 CHAR(30),s_dist_04 CHAR(30),s_dist_05 CHAR(30),s_dist_06 CHAR(30),s_dist_07 CHAR(30),s_dist_08 CHAR(30),s_dist_09 CHAR(30),s_dist_10 CHAR(30),s_ytd float,s_order_cnt int,s_remote_cnt int,s_data CHAR(50));
--
load ../../src/test/performance_test/table_data/stock.csv into stock;

CREATE TABLE district (d_id int,w_id int,d_name CHAR(30),d_street_1 CHAR(30),d_street_2 CHAR(30),d_city CHAR(30),d_state CHAR(2),d_zip CHAR(15),d_tax float,d_ytd float,d_next_o_id int);
--
load ../../src/test/performance_test/table_data/district.csv into district;

CREATE TABLE item (i_id INT,i_im_id INT,i_name CHAR(30),i_price float,i_data CHAR(50));
--
load ../../src/test/performance_test/table_data/item.csv into item;

CREATE TABLE new_orders (no_o_id int,no_d_id int,no_w_id int);
--
load ../../src/test/performance_test/table_data/new_orders.csv into new_orders;

CREATE TABLE order_line (ol_o_id int,ol_d_id int,ol_w_id int,ol_number int,ol_i_id int,ol_supply_W_id int,ol_delivery_d datetime,ol_quantity int,ol_amount float,ol_dist_info CHAR(30));
--
load ../../src/test/performance_test/table_data/order_line.csv into order_line;

CREATE TABLE orders (o_id int,o_d_id int,o_w_id int,o_c_id int,o_entry_d datetime,o_carrier_id int,o_ol_cnt int,o_all_local int);
--
load ../../src/test/performance_test/table_data/orders.csv into orders;

select count(*) from warehouse;
select count(*) from customer;
select count(*) from history;
select count(*) from stock;
select count(*) from district;
select count(*) from item;
select count(*) from new_orders;
select count(*) from order_line;
select count(*) from orders;