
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

insert into order_line values (3001,1, 1, 1,1, 1, '2025-08-01 17:41:07', 5, 0.5, '9sdBcaMUmFtTDgsWOOu53Jjk');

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

insert into history values(3002, 1, 1, 1, 1, 1, 11.5,'XwT8nSbFmr4n5Mel0l54co0p');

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
