-- ---------------------------------------------------------------------------
-- 实验三：医院诊疗系统 数据库建表脚本（SQLite 3）
--
-- 说明：
--   1. 程序首次运行时由 db/database.cpp 的 Database::createSchema() 自动执行等价 DDL，
--      本文件是同一套结构的可读版本，便于用 sqlite3 / DB 工具查看或重建。
--   2. 相对指导书给出的结构做了以下调整（报告中有说明）：
--      · 所有表补齐主键类型与 NOT NULL 约束；
--      · Patient.ID_CARD 加 UNIQUE，防止同一患者重复建档；
--      · Patient.SEX 加 CHECK(SEX IN (1,2))，只允许 1=男 / 2=女；
--      · Patient 增加 DOCTOR_ID 外键（就诊医生），Doctor 增加 DEPARTMENT_ID 外键（所属科室），
--        使三张选做表真正形成关系；
--      · 所有金额/身高体重类字段用 REAL，时间统一 TEXT（yyyy-MM-dd HH:mm:ss，便于排序与显示）；
--      · 为常用检索列建索引（姓名、身份证、操作时间）。
--   3. 执行方式：sqlite3 hospital.db < sql/schema.sql
-- ---------------------------------------------------------------------------

PRAGMA foreign_keys = ON;

-- 科室
CREATE TABLE IF NOT EXISTS Department (
    ID       TEXT PRIMARY KEY,
    NAME     TEXT NOT NULL UNIQUE,
    LOCATION TEXT,
    PHONE    TEXT
);

-- 医生（属于某个科室）
CREATE TABLE IF NOT EXISTS Doctor (
    ID            TEXT PRIMARY KEY,
    EMPLOYEENO    TEXT NOT NULL UNIQUE,
    NAME          TEXT NOT NULL,
    SEX           INTEGER NOT NULL DEFAULT 1 CHECK (SEX IN (1, 2)),
    TITLE         TEXT,
    DEPARTMENT_ID TEXT REFERENCES Department(ID),
    PHONE         TEXT
);

-- 登录用户
CREATE TABLE IF NOT EXISTS User (
    ID               TEXT PRIMARY KEY,
    FULLNAME         TEXT NOT NULL,
    USERNAME         TEXT NOT NULL UNIQUE,
    PASSWORD         TEXT NOT NULL,
    ROLE             TEXT NOT NULL DEFAULT 'doctor',
    CREATEDTIMESTAMP TEXT NOT NULL DEFAULT (datetime('now', 'localtime'))
);

-- 患者（主表）
CREATE TABLE IF NOT EXISTS Patient (
    ID               TEXT PRIMARY KEY,
    ID_CARD          TEXT NOT NULL UNIQUE,
    NAME             TEXT NOT NULL,
    SEX              INTEGER NOT NULL CHECK (SEX IN (1, 2)),
    DOB              TEXT,
    HEIGHT           REAL,
    WEIGHT           REAL,
    MOBILEPHONE      TEXT,
    AGE              INTEGER,
    DOCTOR_ID        TEXT REFERENCES Doctor(ID),
    CREATEDTIMESTAMP TEXT NOT NULL DEFAULT (datetime('now', 'localtime'))
);

-- 用户操作记录
CREATE TABLE IF NOT EXISTS History (
    ID        INTEGER PRIMARY KEY AUTOINCREMENT,
    USER_ID   TEXT,
    USERNAME  TEXT,
    EVENT     TEXT NOT NULL,
    TIMESTAMP TEXT NOT NULL DEFAULT (datetime('now', 'localtime'))
);

CREATE INDEX IF NOT EXISTS idx_patient_name   ON Patient(NAME);
CREATE INDEX IF NOT EXISTS idx_patient_idcard ON Patient(ID_CARD);
CREATE INDEX IF NOT EXISTS idx_history_ts     ON History(TIMESTAMP);

-- ---------------------------------------------------------------------------
-- 演示数据（与 db/database.cpp 的 seedData() 一致）
-- ---------------------------------------------------------------------------
INSERT INTO Department(ID, NAME, LOCATION, PHONE) VALUES
    ('D001', '内科', '门诊楼2层', '0769-22861001'),
    ('D002', '外科', '门诊楼3层', '0769-22861002'),
    ('D003', '儿科', '门诊楼1层', '0769-22861003'),
    ('D004', '骨科', '住院部5层', '0769-22861004');

INSERT INTO Doctor(ID, EMPLOYEENO, NAME, SEX, TITLE, DEPARTMENT_ID, PHONE) VALUES
    ('DC01', 'E1001', '张伟', 1, '主任医师',   'D001', '13800000001'),
    ('DC02', 'E1002', '李静', 2, '副主任医师', 'D003', '13800000002'),
    ('DC03', 'E1003', '王强', 1, '主治医师',   'D002', '13800000003'),
    ('DC04', 'E1004', '赵敏', 2, '住院医师',   'D004', '13800000004');

INSERT INTO User(ID, FULLNAME, USERNAME, PASSWORD, ROLE) VALUES
    ('U001', '系统管理员', 'admin',    '123456', 'admin'),
    ('U002', '张伟',       'doctor01', '123456', 'doctor');

INSERT INTO Patient(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, DOCTOR_ID, CREATEDTIMESTAMP) VALUES
    ('P0001', '441900199003071234', '陈志强', 1, '1990-03-07', 175.5, 72.0, '13900000001', 34, 'DC01', '2026-11-01 09:12:00'),
    ('P0002', '441900199512180026', '林淑仪', 2, '1995-12-18', 162.0, 53.5, '13900000002', 30, 'DC01', '2026-11-01 09:20:00'),
    ('P0003', '441900200108204517', '黄俊杰', 1, '2001-08-20', 180.0, 68.0, '13900000003', 24, 'DC03', '2026-11-01 10:02:00'),
    ('P0004', '441900200703112042', '吴嘉怡', 2, '2007-03-11', 155.0, 45.0, '13900000004', 18, 'DC02', '2026-11-02 08:45:00'),
    ('P0005', '441900198806253311', '周建华', 1, '1988-06-25', 170.0, 80.5, '13900000005', 37, 'DC04', '2026-11-02 14:11:00'),
    ('P0006', '441900196504302238', '何秀兰', 2, '1965-04-30', 158.0, 59.0, '13900000006', 60, 'DC01', '2026-11-03 09:05:00'),
    ('P0007', '441900199909091519', '梁文博', 1, '1999-09-09', 172.0, 65.0, '13900000007', 26, 'DC03', '2026-11-03 15:30:00'),
    ('P0008', '441900201406157724', '苏琳琳', 2, '2014-06-15', 148.0, 38.5, '13900000008', 11, 'DC02', '2026-11-03 16:08:00');
