-- 01_schema.sql
-- MedFlow - Task 3 (Week 1): database schema.
-- Creates the 7 tables from section 11.1 of the proposal report.
--
-- Run it on Computer 1:
--   psql -d medflow -f sql/01_schema.sql
--
-- Safe to run again: it drops the old tables first.
-- WARNING: that also deletes all data in them. Use it only while developing.

DROP TABLE IF EXISTS change_log       CASCADE;
DROP TABLE IF EXISTS applied_ops      CASCADE;
DROP TABLE IF EXISTS transfer_request CASCADE;
DROP TABLE IF EXISTS stock_movement   CASCADE;
DROP TABLE IF EXISTS batch            CASCADE;
DROP TABLE IF EXISTS medicine         CASCADE;
DROP TABLE IF EXISTS pharmacy         CASCADE;

-- One row per pharmacy (one per MedFlow node).
CREATE TABLE pharmacy (
    id              SERIAL  PRIMARY KEY,
    name            TEXT    NOT NULL,
    zone            TEXT    NOT NULL,
    lead_time_days  INTEGER NOT NULL CHECK (lead_time_days >= 0)
);

-- The shared medicine catalogue, e.g. Napa / 500 mg / tablet / strip.
CREATE TABLE medicine (
    id        SERIAL PRIMARY KEY,
    name      TEXT   NOT NULL,
    strength  TEXT   NOT NULL,
    form      TEXT   NOT NULL,
    unit      TEXT   NOT NULL,
    UNIQUE (name, strength, form)
);

-- One lot of one medicine at one pharmacy, with one expiry date.
-- qty can never go below 0 (proposal: CHECK qty >= 0).
-- version goes up by 1 on every change (used for conflict checks).
CREATE TABLE batch (
    id           SERIAL  PRIMARY KEY,
    medicine_id  INTEGER NOT NULL REFERENCES medicine (id),
    pharmacy_id  INTEGER NOT NULL REFERENCES pharmacy (id),
    batch_code   TEXT    NOT NULL,
    expiry_date  DATE    NOT NULL,
    qty          INTEGER NOT NULL CHECK (qty >= 0),
    version      INTEGER NOT NULL DEFAULT 0,
    UNIQUE (pharmacy_id, medicine_id, batch_code)
);

-- Every receipt, sale and transfer, one row per batch touched.
CREATE TABLE stock_movement (
    id        SERIAL    PRIMARY KEY,
    batch_id  INTEGER   NOT NULL REFERENCES batch (id),
    type      TEXT      NOT NULL
              CHECK (type IN ('RECEIVE', 'SALE', 'TRANSFER_OUT', 'TRANSFER_IN')),
    qty       INTEGER   NOT NULL CHECK (qty > 0),
    time      TIMESTAMP NOT NULL DEFAULT now(),
    op_id     UUID      NOT NULL
);

-- A suggested move of stock from one pharmacy to another.
CREATE TABLE transfer_request (
    id             SERIAL  PRIMARY KEY,
    medicine_id    INTEGER NOT NULL REFERENCES medicine (id),
    from_pharmacy  INTEGER NOT NULL REFERENCES pharmacy (id),
    to_pharmacy    INTEGER NOT NULL REFERENCES pharmacy (id),
    batch_id       INTEGER NOT NULL REFERENCES batch (id),
    qty            INTEGER NOT NULL CHECK (qty > 0),
    status         TEXT    NOT NULL DEFAULT 'SUGGESTED'
                   CHECK (status IN ('SUGGESTED', 'ACCEPTED', 'COMPLETED', 'DECLINED')),
    CHECK (from_pharmacy <> to_pharmacy)
);

-- Every operation already applied, so replaying it again does nothing.
CREATE TABLE applied_ops (
    op_id       UUID      PRIMARY KEY,
    node_id     TEXT      NOT NULL,
    applied_at  TIMESTAMP NOT NULL DEFAULT now()
);

-- What changed and when. Nodes read the rows they missed after reconnecting.
CREATE TABLE change_log (
    id           SERIAL    PRIMARY KEY,
    table_name   TEXT      NOT NULL,
    row_id       INTEGER   NOT NULL,
    pharmacy_id  INTEGER   REFERENCES pharmacy (id),
    changed_at   TIMESTAMP NOT NULL DEFAULT now()
);
