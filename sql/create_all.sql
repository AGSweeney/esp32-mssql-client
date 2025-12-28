-- =============================================
-- ESP32 MSSQL Client - Complete Setup Script
-- =============================================
-- This script runs the complete database setup:
--   1. Creates the database
--   2. Creates all tables
--   3. Creates all indexes
-- 
-- Usage: Run this script as a SQL Server administrator
--        or user with CREATE DATABASE permissions
-- 
-- Author: Adam G. Sweeney <agsweeney@gmail.com>
-- Created: 2025-01-28
-- =============================================

-- Step 1: Create the database
-- =============================================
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

-- Step 2: Switch to the database
-- =============================================
USE ESP32_SensorData;
GO

-- Step 3: Create SensorData table
-- =============================================
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[SensorData]') AND type in (N'U'))
BEGIN
    CREATE TABLE [dbo].[SensorData] (
        [id] INT IDENTITY(1,1) NOT NULL,
        [timestamp] DATETIME NOT NULL DEFAULT GETDATE(),
        [value] FLOAT NOT NULL,
        [device_id] VARCHAR(50) NOT NULL,
        [sensor_type] VARCHAR(50) NOT NULL,
        
        CONSTRAINT [PK_SensorData] PRIMARY KEY CLUSTERED ([id] ASC)
            WITH (PAD_INDEX = OFF, STATISTICS_NORECOMPUTE = OFF, 
                  IGNORE_DUP_KEY = OFF, ALLOW_ROW_LOCKS = ON, 
                  ALLOW_PAGE_LOCKS = ON) ON [PRIMARY]
    ) ON [PRIMARY];
    
    PRINT 'Table SensorData created successfully.';
END
ELSE
BEGIN
    PRINT 'Table SensorData already exists.';
END
GO

-- Step 4: Create Indexes
-- =============================================

-- Index on device_id
IF NOT EXISTS (SELECT * FROM sys.indexes WHERE name = 'IX_SensorData_DeviceId' AND object_id = OBJECT_ID('dbo.SensorData'))
BEGIN
    CREATE NONCLUSTERED INDEX [IX_SensorData_DeviceId]
    ON [dbo].[SensorData] ([device_id] ASC)
    WITH (PAD_INDEX = OFF, STATISTICS_NORECOMPUTE = OFF, 
          SORT_IN_TEMPDB = OFF, DROP_EXISTING = OFF, 
          ONLINE = OFF, ALLOW_ROW_LOCKS = ON, 
          ALLOW_PAGE_LOCKS = ON) ON [PRIMARY];
    
    PRINT 'Index IX_SensorData_DeviceId created successfully.';
END
GO

-- Index on timestamp
IF NOT EXISTS (SELECT * FROM sys.indexes WHERE name = 'IX_SensorData_Timestamp' AND object_id = OBJECT_ID('dbo.SensorData'))
BEGIN
    CREATE NONCLUSTERED INDEX [IX_SensorData_Timestamp]
    ON [dbo].[SensorData] ([timestamp] DESC)
    WITH (PAD_INDEX = OFF, STATISTICS_NORECOMPUTE = OFF, 
          SORT_IN_TEMPDB = OFF, DROP_EXISTING = OFF, 
          ONLINE = OFF, ALLOW_ROW_LOCKS = ON, 
          ALLOW_PAGE_LOCKS = ON) ON [PRIMARY];
    
    PRINT 'Index IX_SensorData_Timestamp created successfully.';
END
GO

-- Composite index on device_id and timestamp
IF NOT EXISTS (SELECT * FROM sys.indexes WHERE name = 'IX_SensorData_DeviceId_Timestamp' AND object_id = OBJECT_ID('dbo.SensorData'))
BEGIN
    CREATE NONCLUSTERED INDEX [IX_SensorData_DeviceId_Timestamp]
    ON [dbo].[SensorData] ([device_id] ASC, [timestamp] DESC)
    WITH (PAD_INDEX = OFF, STATISTICS_NORECOMPUTE = OFF, 
          SORT_IN_TEMPDB = OFF, DROP_EXISTING = OFF, 
          ONLINE = OFF, ALLOW_ROW_LOCKS = ON, 
          ALLOW_PAGE_LOCKS = ON) ON [PRIMARY];
    
    PRINT 'Index IX_SensorData_DeviceId_Timestamp created successfully.';
END
GO

-- Index on sensor_type
IF NOT EXISTS (SELECT * FROM sys.indexes WHERE name = 'IX_SensorData_SensorType' AND object_id = OBJECT_ID('dbo.SensorData'))
BEGIN
    CREATE NONCLUSTERED INDEX [IX_SensorData_SensorType]
    ON [dbo].[SensorData] ([sensor_type] ASC)
    WITH (PAD_INDEX = OFF, STATISTICS_NORECOMPUTE = OFF, 
          SORT_IN_TEMPDB = OFF, DROP_EXISTING = OFF, 
          ONLINE = OFF, ALLOW_ROW_LOCKS = ON, 
          ALLOW_PAGE_LOCKS = ON) ON [PRIMARY];
    
    PRINT 'Index IX_SensorData_SensorType created successfully.';
END
GO

-- =============================================
-- Setup Complete
-- =============================================
PRINT '';
PRINT '=============================================';
PRINT 'ESP32 MSSQL Client Database Setup Complete!';
PRINT '=============================================';
PRINT '';
PRINT 'Database: ESP32_SensorData';
PRINT 'Table: SensorData';
PRINT 'Indexes: 4 indexes created';
PRINT '';
PRINT 'You can now configure your ESP32 device to connect to this database.';
PRINT '';
GO

