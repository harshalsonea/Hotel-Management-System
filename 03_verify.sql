USE hotel_vaj;
SHOW TABLES;
SELECT r.code,r.floor_no,t.name,t.capacity,r.couple_friendly,r.bathtub,r.food,r.extra_bed,r.status
 FROM rooms r JOIN room_types t ON t.id=r.type_id ORDER BY r.floor_no,r.code;
SELECT s.id,s.guest_ref,s.state,r.code FROM stays s JOIN rooms r ON s.room_id=r.id;
SELECT stay_id,kind,quantity,unit_price_p/100 AS unit_rs,amount_p/100 AS amount_rs FROM charges;
SELECT stay_id,ref,amount_p/100 AS paid_rs,paid_at FROM payments;
