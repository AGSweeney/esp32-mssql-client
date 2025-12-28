# SQL Scripts for ESP32 MSSQL Client

This directory contains SQL scripts for setting up the database and tables for the ESP32 MSSQL Client project.

## Scripts

### `create_all.sql` ⭐ **Recommended**
Complete setup script that creates everything in one go:
- Creates the database
- Creates the SensorData table
- Creates all indexes

**Usage:**
```bash
sqlcmd -S your_server -U your_username -P your_password -i create_all.sql
```

Or run directly in SQL Server Management Studio (SSMS).

### `create_database.sql`
Creates only the database `ESP32_SensorData`.

**Usage:**
```bash
sqlcmd -S your_server -U your_username -P your_password -i create_database.sql
```

### `create_tables.sql`
Creates the SensorData table and indexes. Assumes the database already exists.

**Usage:**
```bash
sqlcmd -S your_server -U your_username -P your_password -d ESP32_SensorData -i create_tables.sql
```

### `sample_queries.sql`
Useful sample queries for working with the SensorData table:
- Basic queries (all data, recent data)
- Device-specific queries
- Sensor type queries
- Time-based queries
- Statistics queries
- Maintenance queries

## Quick Start

1. **Run the complete setup:**
   ```bash
   sqlcmd -S localhost -U sa -P YourPassword -i create_all.sql
   ```

2. **Verify the setup:**
   ```sql
   USE ESP32_SensorData;
   SELECT COUNT(*) FROM SensorData;
   ```

3. **Configure your ESP32 device:**
   - Use the web UI at `http://<ESP32_IP>`
   - Database name: `ESP32_SensorData`
   - Table name: `SensorData`

## Database Schema

![Database Data](../images/database_data.png)

*Example sensor data stored in the SensorData table*

### SensorData Table

| Column | Type | Description |
|--------|------|-------------|
| id | INT IDENTITY(1,1) | Primary key, auto-incrementing |
| timestamp | DATETIME | Reading timestamp (defaults to current time) |
| value | FLOAT | Sensor reading value |
| device_id | VARCHAR(50) | ESP32 device identifier |
| sensor_type | VARCHAR(50) | Type of sensor (e.g., "Temperature", "Humidity") |

### Indexes

- **PK_SensorData**: Primary key on `id`
- **IX_SensorData_DeviceId**: Index on `device_id` for device filtering
- **IX_SensorData_Timestamp**: Index on `timestamp` for time-based queries
- **IX_SensorData_DeviceId_Timestamp**: Composite index for device-specific time queries
- **IX_SensorData_SensorType**: Index on `sensor_type` for sensor type filtering

## Permissions Required

To run the setup scripts, the SQL Server user needs:
- `CREATE DATABASE` permission (for `create_database.sql` and `create_all.sql`)
- `CREATE TABLE` permission
- `CREATE INDEX` permission

Alternatively, you can run the scripts as a SQL Server administrator.

## Customization

### Changing the Database Name

To use a different database name, edit the scripts and replace:
- `ESP32_SensorData` with your preferred name

### Adding More Tables

You can extend `create_tables.sql` to add additional tables. Example:

```sql
-- Example: Create a Devices table
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[Devices]') AND type in (N'U'))
BEGIN
    CREATE TABLE [dbo].[Devices] (
        [device_id] VARCHAR(50) NOT NULL PRIMARY KEY,
        [device_name] VARCHAR(100) NULL,
        [location] VARCHAR(100) NULL,
        [created_at] DATETIME NOT NULL DEFAULT GETDATE()
    );
    PRINT 'Table Devices created successfully.';
END
GO
```

## Troubleshooting

### Error: "Database already exists"
The scripts use `IF NOT EXISTS` checks, so this is safe to ignore. The scripts are idempotent and can be run multiple times.

### Error: "Cannot open database"
Make sure you're connected to the correct SQL Server instance and have the necessary permissions.

### Error: "Table already exists"
This is expected if the table has been created previously. The script will skip table creation if it already exists.

## Notes

- The scripts use `IF NOT EXISTS` checks, making them safe to run multiple times
- All scripts are idempotent - they can be re-run without causing errors
- Indexes are created for optimal query performance
- The default database name is `ESP32_SensorData` but can be customized

## Author

**Adam G. Sweeney** <agsweeney@gmail.com>

## License

MIT License - See the main project LICENSE file for details.

