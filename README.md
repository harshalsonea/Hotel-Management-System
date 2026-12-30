# Hotel VAJ
**Duo 02 | C + Windows Win32 API + MySQL 8.4**

Original burgundy/cream hotel booking application with a room-card browser, floor and amenity filters, front desk modules, service catalogue, and itemized billing. It is inspired by common hotel booking workflows but is not a clone of any commercial interface. It is a local academic demo; no actual hotel listings, user accounts, online booking or payment gateway.

## 1. Setup (Hinglish)

1. ZIP extract karo and **Hotel_VAJ** folder VS Code mein open karo.
2. MySQL Workbench open karo and local MySQL Server 8.4 connection select karo.
3. Open SQL Script > sql/01_schema.sql > execute complete script (lightning button).
4. Open and execute sql/02_seed.sql. This creates eight sample rooms, four stay floors, reception and fixed service price catalogue.
5. Optional: sql/03_verify.sql execute karke tables check karo.
6. Existing **duo_02_lab** database delete ya modify mat karo. New project **hotel_vaj** database use karta hai. Existing booking records automatically migrate nahi hote.
7. VS Code Terminal (PowerShell) mein:

```powershell
gcc --version
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\run.ps1
```

Build output: build\HotelVAJ.exe. GCC and MySQL must both be x64. MySQL Server installation must contain include/mysql.h, lib and libmysql.dll. Workbench alone is not the C connector. If the MySQL path differs:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1 -MysqlHome "D:\MySQL\MySQL Server 8.4"
powershell -NoProfile -ExecutionPolicy Bypass -File .\run.ps1 -MysqlHome "D:\MySQL\MySQL Server 8.4"
```

Direct GCC equivalent (run from this folder):
```powershell
gcc main_gui.c -o HotelVAJ.exe -I"C:\Program Files\MySQL\MySQL Server 8.4\include" -L"C:\Program Files\MySQL\MySQL Server 8.4\lib" -lmysql -luser32 -lgdi32 -lcomctl32 -mwindows
```
Use the scripts to copy the runtime DLL to the correct directory.

8. GUI login screen: Host 127.0.0.1, port 3306 (or your port), username root (or a local account with SELECT/INSERT/UPDATE permissions for hotel_vaj), then your own MySQL password. It is not hardcoded. Do not share your password in chat. Use invented guest names.

## 2. Demo workflow: book a room, add services, get paid

- Explore rooms > Find rooms (all filters); select today's date and tomorrow; choose a category/floor/amenity as needed. The room cards show current physical availability and today's reference rate. Actual booking verifies each requested night and snapshots each effective nightly rate.
- Click an available room card, enter fictional guest reference and party size, Reserve room. Note the stay ID.
- Guest desk > Check in > stay ID. Today's date must be within the stay.
- Food & services displays the catalogue. Select a fixed service code (or go to Billing & payments > Add fixed service charge). Quantity means bed-nights, meals or orders.
- Review bill shows rent, individual extra charges, net extras, total, payments and remaining due.
- Post payment: enter stay ID, unique receipt (e.g. DEMO-001), amount in **rupees** (e.g. 1000.50). Leave amount empty to record the full remaining balance. This posts a fictional local ledger record; it does not collect money online.
- Immediately see saved payments. Review bill again. A duplicate receipt or overpayment is rejected.
- Guest desk > Checkout and queue cleaning. Only zero balance permits checkout.
- Housekeeping > Pending cleaning queue > Inspect room; oldest cleaning ID, PASS (available) or REPAIR (blocked). Reopen repaired room later.
- Use charge history to identify original charge ID for compensating reversal. A reversal that creates a credit balance is rejected; refundable credits are not implemented.

## 3. New features

| Floor | Assigned type | Capacity | Initial rate Rs/night |
|---|---|---:|---:|
| 0 | Reception and Restaurant | Public area | — |
| 1 | Standard | 2 | 1200 |
| 2 | Deluxe | 3 | 2000 |
| 3 | Suite | 4 | 3500 |
| 4 | Family Suite | 6 | 5000 |

Floor management allows new floors and new room categories. Existing floor categories cannot be reassigned while rooms exist. Floor 0 is not a guest floor. Room registration requires correct category for its floor; update room amenities only if it is available with no active booking. Flags: couple friendly, bathtub, food (NONE/VEG/NONVEG/BOTH) and extra bed. These are local room attributes, not a verification of real hotel policies.

Fixed service catalogue stores rates in integer paise. Reception enters rupees when setting a price. Service selection automatically calculates quantity times unit price and freezes that unit price in charges. Food and bed availability are validated against the assigned room. Extra beds are charged per bed-night; they do not change the base room capacity. Select the appropriate room for the party size. Food service charges are per meal/order, not included in the room rent.

Default prices: BED_SINGLE Rs 500, BED_DOUBLE Rs 800, BREAKFAST_VEG Rs 150, MEAL_VEG Rs 250, MEAL_NONVEG Rs 350, LAUNDRY Rs 200. Edit prices in Food & services > Set fixed service price. Existing bill entries do not change when catalogue price changes.

Room images: original GDI room illustrations are built in. Optional permitted BMP photos can be placed in assets/; see assets/README.txt. Rate reference on cards is today's rate, not an all-night quote. The full bill uses the frozen booked prices.

## 4. Code / partner split

The single integrated main_gui.c is intentionally simple to build with GCC. Its comments mark Partner A, Partner B, shared DB and GUI sections. It has the six operations per partner, plus floor management, room amenities, fixed services, extended search, and the original data structures.

- A: room types and rate, date validation, availability array, reservation, move, cancel, draft stack; functions stay_search, stay_reserve, stay_move, night_available, draft_push/pop, floor_set.
- B: check-in, signed extra ledger and reversals, partial/full payment, balance, checkout, FIFO inspection; functions guest_checkin, add_fixed_charge, guest_bill, guest_payment, guest_settle, guest_inspect, ledger_total, queue_pop.
- Shared: db_open, prepared statements, transaction guard, audit, view_query, Win32 GUI. Login reads local env vars HOTEL_DB_HOST/PORT/USER/PASSWORD as optional starting values.
- MySQL uses one active-night unique key and a transaction guard to serialize writes; composite foreign key enforces floor assignment, service catalogue preserves historical unit prices. Store real money as paise (integer), not floating-point.

No fabricated 500,000-line-per-author or 1,000,000-line count claim. This is one compact integrated demonstration, not the handbook's requested per-partner source-file separation or authorship evidence; check that your instructor accepts the simplified layout. Do not use this as a production hotel system.

## 5. Testing & troubleshooting

Portable core checks were compiled with GCC using a **test-only** MySQL declarations shim with unused database functions removed by the linker. They cover date ranges, array, stack, ledger, queue and exact rupee parsing plus amenities. They do not test the real client or server.

On Windows, run:
```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\test.ps1
```
Then follow tests/live_test_plan.md. Windows EXE/linking, native GUI and actual MySQL transactions have not been tested on your PC or with live MySQL 8.4 in the creation environment. Build the EXE locally and verify first. There is no precompiled EXE.

- Permission denied on EXE: close the running app then build.
- Missing main_gui.c: open the correct extracted folder; verify `Get-ChildItem`.
- Access denied: check host, port, username, password and DB permissions.
- Missing table/column: run 01_schema and 02_seed under hotel_vaj, not the old database.
- Missing DLL: check your official MySQL x64 C client install and run build.ps1/run.ps1.
- A payment cannot be posted before check-in or above the outstanding balance; use Review bill first. The demo does not connect to a bank, UPI or payment provider.
- Old SQL protocol error: transaction control uses mysql_query("START TRANSACTION") and mysql_commit/mysql_rollback, not prepared transaction statements.
