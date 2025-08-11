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
CREATE TABLE order_line (ol_o_id INT, ol_d_id INT, ol_w_id INT, ol_number INT, ol_i_id INT, ol_supply_W_id INT, ol_delivery_d datetime, ol_quantity INT, ol_amount FLOAT, ol_dist_info CHAR(30));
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
