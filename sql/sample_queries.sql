-- =============================================
-- ESP32 MSSQL Client - Sample Queries
-- =============================================
-- Useful queries for working with SensorData
-- 
-- Author: Adam G. Sweeney <agsweeney@gmail.com>
-- Created: 2025-01-28
-- =============================================

USE ESP32_SensorData;
GO

-- =============================================
-- Basic Queries
-- =============================================

-- Get all sensor data (most recent first)
SELECT 
    id,
    timestamp,
    value,
    device_id,
    sensor_type
FROM SensorData
ORDER BY timestamp DESC;

-- Get last 100 records
SELECT TOP 100
    id,
    timestamp,
    value,
    device_id,
    sensor_type
FROM SensorData
ORDER BY timestamp DESC;

-- =============================================
-- Device-Specific Queries
-- =============================================

-- Get all data for a specific device
SELECT 
    id,
    timestamp,
    value,
    sensor_type
FROM SensorData
WHERE device_id = 'ESP32-001'
ORDER BY timestamp DESC;

-- Get latest reading for each device
SELECT 
    device_id,
    sensor_type,
    value,
    timestamp
FROM (
    SELECT 
        device_id,
        sensor_type,
        value,
        timestamp,
        ROW_NUMBER() OVER (PARTITION BY device_id, sensor_type ORDER BY timestamp DESC) AS rn
    FROM SensorData
) ranked
WHERE rn = 1
ORDER BY device_id, sensor_type;

-- =============================================
-- Sensor Type Queries
-- =============================================

-- Get all data for a specific sensor type
SELECT 
    id,
    timestamp,
    value,
    device_id
FROM SensorData
WHERE sensor_type = 'Temperature'
ORDER BY timestamp DESC;

-- Get average value by sensor type
SELECT 
    sensor_type,
    AVG(value) AS average_value,
    MIN(value) AS min_value,
    MAX(value) AS max_value,
    COUNT(*) AS reading_count
FROM SensorData
GROUP BY sensor_type;

-- =============================================
-- Time-Based Queries
-- =============================================

-- Get data from last 24 hours
SELECT 
    id,
    timestamp,
    value,
    device_id,
    sensor_type
FROM SensorData
WHERE timestamp >= DATEADD(HOUR, -24, GETDATE())
ORDER BY timestamp DESC;

-- Get data from last hour
SELECT 
    id,
    timestamp,
    value,
    device_id,
    sensor_type
FROM SensorData
WHERE timestamp >= DATEADD(HOUR, -1, GETDATE())
ORDER BY timestamp DESC;

-- Get hourly averages for today
SELECT 
    device_id,
    sensor_type,
    DATEPART(HOUR, timestamp) AS hour,
    AVG(value) AS average_value,
    COUNT(*) AS reading_count
FROM SensorData
WHERE CAST(timestamp AS DATE) = CAST(GETDATE() AS DATE)
GROUP BY device_id, sensor_type, DATEPART(HOUR, timestamp)
ORDER BY device_id, sensor_type, hour;

-- =============================================
-- Statistics Queries
-- =============================================

-- Get total record count
SELECT COUNT(*) AS total_records FROM SensorData;

-- Get record count by device
SELECT 
    device_id,
    COUNT(*) AS record_count
FROM SensorData
GROUP BY device_id
ORDER BY record_count DESC;

-- Get record count by sensor type
SELECT 
    sensor_type,
    COUNT(*) AS record_count
FROM SensorData
GROUP BY sensor_type
ORDER BY record_count DESC;

-- Get statistics by device and sensor type
SELECT 
    device_id,
    sensor_type,
    COUNT(*) AS reading_count,
    AVG(value) AS average_value,
    MIN(value) AS min_value,
    MAX(value) AS max_value,
    STDEV(value) AS standard_deviation
FROM SensorData
GROUP BY device_id, sensor_type
ORDER BY device_id, sensor_type;

-- =============================================
-- Maintenance Queries
-- =============================================

-- Delete old data (older than 30 days)
-- UNCOMMENT TO USE - BE CAREFUL!
/*
DELETE FROM SensorData
WHERE timestamp < DATEADD(DAY, -30, GETDATE());
*/

-- Get table size information
SELECT 
    t.NAME AS TableName,
    s.Name AS SchemaName,
    p.rows AS RowCounts,
    SUM(a.total_pages) * 8 AS TotalSpaceKB, 
    SUM(a.used_pages) * 8 AS UsedSpaceKB, 
    (SUM(a.total_pages) - SUM(a.used_pages)) * 8 AS UnusedSpaceKB
FROM 
    sys.tables t
INNER JOIN      
    sys.indexes i ON t.OBJECT_ID = i.object_id
INNER JOIN 
    sys.partitions p ON i.object_id = p.OBJECT_ID AND i.index_id = p.index_id
INNER JOIN 
    sys.allocation_units a ON p.partition_id = a.container_id
LEFT OUTER JOIN 
    sys.schemas s ON t.schema_id = s.schema_id
WHERE 
    t.NAME = 'SensorData'
    AND t.is_ms_shipped = 0
    AND i.OBJECT_ID > 255 
GROUP BY 
    t.Name, s.Name, p.Rows
ORDER BY 
    t.Name;

-- =============================================
-- End of Sample Queries
-- =============================================

