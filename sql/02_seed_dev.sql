-- 02_seed_dev.sql
-- MedFlow - Task 14 (Week 4): 3 fictional pharmacies for development.
-- Pharmacies are created here, not from the MedFlow menu. Without them there
-- is no place to receive stock.
--
-- Run it once, after 01_schema.sql:
--   psql -d medflow -f sql/02_seed_dev.sql
--
-- Safe to run again: it never deletes or changes anything that already exists.

INSERT INTO pharmacy (id, name, zone, lead_time_days) VALUES
    (1, 'Mirpur Pharmacy',    'Mirpur',    5),
    (2, 'Uttara Pharmacy',    'Uttara',    5),
    (3, 'Dhanmondi Pharmacy', 'Dhanmondi', 3)
ON CONFLICT (id) DO NOTHING;

-- We chose the ids ourselves, so tell PostgreSQL where to continue counting.
SELECT setval('pharmacy_id_seq', (SELECT max(id) FROM pharmacy)) AS last_pharmacy_id;
