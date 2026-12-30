# Live tests to run on Windows with MySQL 8.4

Run these in the new hotel_vaj database only. Use fictional names. These are manual integration test cases, not claimed as already passed.

| No | Action | Expected |
|---|---|---|
| 1 | Run schema and seed twice | 8 sample rooms; same floor mappings, no duplicated seed rows |
| 2 | Floor 2 + category Standard, room code TEST_BAD | Rejected: floor is reserved for Deluxe |
| 3 | Register TEST201, floor 2, Deluxe, YES/YES/BOTH/YES | Saved, visible with all amenities |
| 4 | Try changing floor 2 to Suite | Rejected while rooms exist |
| 5 | Explore filter: today to tomorrow, party 2, Deluxe, floor 2, bathtub YES | Matching available Deluxe rooms |
| 6 | Search same date twice, or checkout before arrival | Rejected |
| 7 | Select room TEST201; reserve today to tomorrow with fictional guest | Confirmed stay, stay ID and one frozen nightly rate |
| 8 | Attempt duplicate date booking for TEST201 | Rejected; initial stay remains |
| 9 | Confirmed stay: check in today | Stay CHECKED_IN and room OCCUPIED |
| 10 | Add BED_SINGLE, qty 1; add MEAL_VEG, qty 2 | Two itemized charges: Rs 500 and Rs 500; bill Rs 3000 if nightly rate Rs 2000 |
| 11 | Set catalogue BED_SINGLE price to Rs 600 | Existing charge remains Rs 500; future charges use Rs 600 |
| 12 | Post payment Rs 1000 with unique TEST receipt | Payment history displays Rs 1000; balance Rs 2000 |
| 13 | Try duplicate receipt; try overpaying | Rejected, balance unchanged |
| 14 | Attempt checkout while unpaid | Rejected |
| 15 | Post payment blank amount, new unique receipt | Exact outstanding balance saved |
| 16 | Review bill | Balance Rs 0, itemized extras and both payments accounted for |
| 17 | Checkout | Exactly one pending cleaning record; room CLEANING |
| 18 | Inspect oldest pending task PASS | Room AVAILABLE; if REPAIR then REPAIR until reopen |
| 19 | Restart app and inspect history | Saved records remain |
| 20 | Try posting extra bed to standard room with extra_bed NO | Rejected |
| 21 | On a room with VEG only, try MEAL_NONVEG | Rejected |
| 22 | Add fixed service, reverse original charge before paying it | One negative compensating entry; duplicate reversal rejected |
| 23 | Save/restore draft, then move reservation | LIFO draft restored; replacement nights secured transactionally |
| 24 | Cancel future confirmed stay | Night allocations deactivated; room date range can be booked again |

All price examples are sample values configured by the seed script. Set the arrival to the current database date, not a hardcoded calendar date.
