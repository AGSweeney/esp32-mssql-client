-- =============================================
-- ESP32 MSSQL Client - Database Creation Script
-- =============================================
-- This script creates the database for ESP32 sensor data
-- 
-- Author: Adam G. Sweeney <agsweeney@gmail.com>
-- Created: 2025-01-28
-- =============================================

-- Create the database if it doesn't exist
IF NOT EXISTS (SELECT * FROM sys.databases WHERE name = 'ESP32_SensorData')
BEGIN
    CREATE DATABASE ESP32_SensorData;
    PRINT 'Database ESP32_SensorData created successfully.';
END
ELSE
BEGIN
    PRINT 'Database ESP32_SensorData already exists.';
END
GO

-- Use the newly created database
USE ESP32_SensorData;
GO

-- =============================================
-- End of Database Creation Script
-- =============================================

