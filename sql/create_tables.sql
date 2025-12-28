-- =============================================
-- ESP32 MSSQL Client - Table Creation Script
-- =============================================
-- This script creates the SensorData table for storing
-- sensor readings from ESP32 devices
-- 
-- Author: Adam G. Sweeney <agsweeney@gmail.com>
-- Created: 2025-01-28
-- =============================================

USE ESP32_SensorData;
GO

-- Create SensorData table if it doesn't exist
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

-- =============================================
-- Create Indexes for Better Query Performance
-- =============================================

-- Index on device_id for filtering by device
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

-- Index on timestamp for time-based queries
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

-- Composite index on device_id and timestamp for device-specific time queries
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

-- Index on sensor_type for filtering by sensor type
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
-- End of Table Creation Script
-- =============================================

PRINT '';
PRINT 'All tables and indexes created successfully!';
GO

