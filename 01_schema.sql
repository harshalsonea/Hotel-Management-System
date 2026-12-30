-- Hotel VAJ | Duo 02 | MySQL 8.4
-- A NEW database. The previous duo_02_lab is not changed.
CREATE DATABASE IF NOT EXISTS hotel_vaj CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci;
USE hotel_vaj;

CREATE TABLE IF NOT EXISTS room_types (
 id INT PRIMARY KEY AUTO_INCREMENT,
 name VARCHAR(50) NOT NULL UNIQUE,
 capacity INT NOT NULL CHECK (capacity BETWEEN 1 AND 100)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS floors (
 floor_no INT PRIMARY KEY CHECK (floor_no BETWEEN 0 AND 99),
 label VARCHAR(60) NOT NULL,
 type_id INT NULL,
 UNIQUE KEY floor_type (floor_no,type_id),
 FOREIGN KEY (type_id) REFERENCES room_types(id),
 CHECK ((floor_no=0 AND type_id IS NULL) OR (floor_no>0 AND type_id IS NOT NULL))
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS rooms (
 id INT PRIMARY KEY AUTO_INCREMENT,
 code VARCHAR(20) NOT NULL UNIQUE,
 floor_no INT NOT NULL CHECK (floor_no>0),
 type_id INT NOT NULL,
 couple_friendly TINYINT NOT NULL DEFAULT 0 CHECK(couple_friendly IN (0,1)),
 bathtub TINYINT NOT NULL DEFAULT 0 CHECK(bathtub IN (0,1)),
 food ENUM('NONE','VEG','NONVEG','BOTH') NOT NULL DEFAULT 'NONE',
 extra_bed TINYINT NOT NULL DEFAULT 0 CHECK(extra_bed IN (0,1)),
 status ENUM('AVAILABLE','OCCUPIED','CLEANING','REPAIR') NOT NULL DEFAULT 'AVAILABLE',
 FOREIGN KEY(type_id) REFERENCES room_types(id),
 FOREIGN KEY(floor_no,type_id) REFERENCES floors(floor_no,type_id)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS room_rates (
 id INT PRIMARY KEY AUTO_INCREMENT,
 type_id INT NOT NULL,
 effective_date DATE NOT NULL,
 price_p BIGINT NOT NULL CHECK (price_p BETWEEN 0 AND 1000000000),
 UNIQUE KEY rate_date(type_id,effective_date),
 FOREIGN KEY(type_id) REFERENCES room_types(id)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS stays (
 id INT PRIMARY KEY AUTO_INCREMENT,
 room_id INT NOT NULL,
 guest_ref VARCHAR(100) NOT NULL,
 party_size INT NOT NULL CHECK(party_size BETWEEN 1 AND 100),
 arrival DATE NOT NULL,
 departure DATE NOT NULL,
 state ENUM('CONFIRMED','CHECKED_IN','CHECKED_OUT','CANCELLED') NOT NULL DEFAULT 'CONFIRMED',
 CHECK (departure>arrival),
 FOREIGN KEY(room_id) REFERENCES rooms(id)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS nights (
 id INT PRIMARY KEY AUTO_INCREMENT,
 stay_id INT NOT NULL,
 room_id INT NOT NULL,
 day_on DATE NOT NULL,
 price_p BIGINT NOT NULL CHECK(price_p>=0),
 active TINYINT NOT NULL DEFAULT 1 CHECK(active IN (0,1)),
 active_day DATE GENERATED ALWAYS AS (CASE WHEN active=1 THEN day_on ELSE NULL END) STORED,
 UNIQUE KEY one_active_night(room_id,active_day),
 KEY stay_nights(stay_id,room_id,day_on),
 FOREIGN KEY(stay_id) REFERENCES stays(id),
 FOREIGN KEY(room_id) REFERENCES rooms(id)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS service_catalog (
 code VARCHAR(20) PRIMARY KEY,
 name VARCHAR(70) NOT NULL,
 category ENUM('BED','VEG','NONVEG','OTHER') NOT NULL,
 price_p BIGINT NOT NULL CHECK(price_p BETWEEN 1 AND 1000000000),
 enabled TINYINT NOT NULL DEFAULT 1 CHECK(enabled IN(0,1))
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS charges (
 id INT PRIMARY KEY AUTO_INCREMENT,
 stay_id INT NOT NULL,
 kind VARCHAR(100) NOT NULL,
 amount_p BIGINT NOT NULL,
 service_code VARCHAR(20) NULL,
 quantity INT NULL CHECK(quantity BETWEEN 1 AND 100),
 unit_price_p BIGINT NULL CHECK(unit_price_p>0),
 reversal_of INT NULL UNIQUE,
 created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 FOREIGN KEY(stay_id) REFERENCES stays(id),
 FOREIGN KEY(service_code) REFERENCES service_catalog(code),
 FOREIGN KEY(reversal_of) REFERENCES charges(id),
 CHECK ((service_code IS NULL AND quantity IS NULL AND unit_price_p IS NULL)
     OR (service_code IS NOT NULL AND quantity IS NOT NULL AND unit_price_p IS NOT NULL
          AND amount_p=quantity*unit_price_p))
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS payments (
 id INT PRIMARY KEY AUTO_INCREMENT,
 stay_id INT NOT NULL,
 ref VARCHAR(50) NOT NULL UNIQUE,
 amount_p BIGINT NOT NULL CHECK(amount_p>0),
 paid_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 FOREIGN KEY(stay_id) REFERENCES stays(id)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS cleaning (
 id INT PRIMARY KEY AUTO_INCREMENT,
 room_id INT NOT NULL,
 stay_id INT NOT NULL UNIQUE,
 state ENUM('PENDING','CLEANING','INSPECTED','REPAIR') NOT NULL DEFAULT 'PENDING',
 created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 inspected_at TIMESTAMP NULL DEFAULT NULL,
 FOREIGN KEY(room_id) REFERENCES rooms(id),
 FOREIGN KEY(stay_id) REFERENCES stays(id)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS audit_log (
 id INT PRIMARY KEY AUTO_INCREMENT,
 stay_id INT NULL,
 action VARCHAR(40) NOT NULL,
 details VARCHAR(500) NOT NULL,
 created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
 FOREIGN KEY(stay_id) REFERENCES stays(id)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS operation_guard(id INT PRIMARY KEY) ENGINE=InnoDB;
INSERT IGNORE INTO operation_guard VALUES(1);
