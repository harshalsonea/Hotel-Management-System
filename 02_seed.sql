USE hotel_vaj;
-- Demo rooms and configurable catalogue; running again preserves existing rows.
INSERT IGNORE INTO room_types(name,capacity) VALUES
 ('Standard',2),('Deluxe',3),('Suite',4),('Family Suite',6);
INSERT IGNORE INTO floors(floor_no,label,type_id) VALUES(0,'Reception and Restaurant',NULL);
INSERT IGNORE INTO floors(floor_no,label,type_id)
 SELECT 1,'Standard floor',id FROM room_types WHERE name='Standard';
INSERT IGNORE INTO floors(floor_no,label,type_id)
 SELECT 2,'Deluxe floor',id FROM room_types WHERE name='Deluxe';
INSERT IGNORE INTO floors(floor_no,label,type_id)
 SELECT 3,'Suite floor',id FROM room_types WHERE name='Suite';
INSERT IGNORE INTO floors(floor_no,label,type_id)
 SELECT 4,'Family floor',id FROM room_types WHERE name='Family Suite';
INSERT IGNORE INTO rooms(code,floor_no,type_id,couple_friendly,bathtub,food,extra_bed)
 SELECT CONCAT(f.floor_no,'0',n.n),f.floor_no,f.type_id,
 CASE WHEN f.floor_no=4 THEN 0 ELSE 1 END,
 CASE WHEN f.floor_no>=2 THEN 1 ELSE 0 END,
 CASE WHEN f.floor_no=1 THEN 'VEG' ELSE 'BOTH' END,
 CASE WHEN f.floor_no>=2 THEN 1 ELSE 0 END
 FROM floors f CROSS JOIN (SELECT 1 AS n UNION ALL SELECT 2) n
 WHERE f.floor_no BETWEEN 1 AND 4;
INSERT IGNORE INTO room_rates(type_id,effective_date,price_p)
 SELECT id,'2020-01-01',CASE name
  WHEN 'Standard' THEN 120000 WHEN 'Deluxe' THEN 200000
  WHEN 'Suite' THEN 350000 WHEN 'Family Suite' THEN 500000 END
 FROM room_types WHERE name IN('Standard','Deluxe','Suite','Family Suite');
INSERT IGNORE INTO service_catalog(code,name,category,price_p) VALUES
 ('BED_SINGLE','Single extra bed (per night)','BED',50000),
 ('BED_DOUBLE','Double extra bed (per night)','BED',80000),
 ('BREAKFAST_VEG','Veg breakfast','VEG',15000),
 ('MEAL_VEG','Veg meal','VEG',25000),
 ('MEAL_NONVEG','Non-veg meal','NONVEG',35000),
 ('LAUNDRY','Laundry (per order)','OTHER',20000);
SELECT f.floor_no,f.label,COALESCE(t.name,'Public area') AS reserved_for,t.capacity
 FROM floors f LEFT JOIN room_types t ON t.id=f.type_id ORDER BY f.floor_no;
SELECT * FROM service_catalog;
