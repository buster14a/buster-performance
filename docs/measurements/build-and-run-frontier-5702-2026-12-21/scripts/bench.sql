CREATE TABLE t1(id INTEGER PRIMARY KEY, k INTEGER, v INTEGER, s TEXT);
WITH RECURSIVE cnt(x) AS (SELECT 1 UNION ALL SELECT x+1 FROM cnt WHERE x < 40000)
INSERT INTO t1(id, k, v, s)
SELECT x, (x * 2654435761) & 1023, (x * 1103515245 + 12345) & 65535, 'row_' || (x % 97) FROM cnt;
CREATE INDEX idx_t1_k ON t1(k);
CREATE INDEX idx_t1_s ON t1(s);
SELECT k % 16 AS bucket, COUNT(*), SUM(v), MIN(v), MAX(v) FROM t1 GROUP BY bucket ORDER BY bucket;
SELECT a.s, COUNT(*), SUM(a.v + b.v) FROM t1 a JOIN t1 b ON a.id = b.id + 1 WHERE a.k < 256 GROUP BY a.s ORDER BY a.s LIMIT 20;
UPDATE t1 SET v = (v * 3 + k) & 65535 WHERE k < 512;
SELECT COUNT(*), SUM(v) FROM t1;
