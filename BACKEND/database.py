import psycopg2
import os
from datetime import datetime

# Database connection parameters - adjust as needed
DB_HOST = os.getenv('DB_HOST', 'localhost')
DB_PORT = os.getenv('DB_PORT', '5432')
DB_NAME = os.getenv('DB_NAME', 'iot_data')
DB_USER = os.getenv('DB_USER', 'postgres')
DB_PASSWORD = os.getenv('DB_PASSWORD', 'password')

def get_connection():
    return psycopg2.connect(
        host=DB_HOST,
        port=DB_PORT,
        database=DB_NAME,
        user=DB_USER,
        password=DB_PASSWORD
    )

def create_table():
    """Create hypertable for sensor data in TimescaleDB"""
    conn = get_connection()
    cur = conn.cursor()
    
    # Enable TimescaleDB extension if not already enabled
    cur.execute("CREATE EXTENSION IF NOT EXISTS timescaledb;")
    
    # Create table for sensor data
    cur.execute("""
        CREATE TABLE IF NOT EXISTS sensor_data (
            timestamp TIMESTAMPTZ NOT NULL DEFAULT NOW(),
            umidade DOUBLE PRECISION,
            temperatura DOUBLE PRECISION,
            chama DOUBLE PRECISION,
            gas DOUBLE PRECISION
        );
    """)
    
    # Convert to hypertable
    cur.execute("SELECT create_hypertable('sensor_data', 'timestamp', if_not_exists => TRUE);")
    
    conn.commit()
    cur.close()
    conn.close()

def insert_sensor_data(umidade, temperatura, chama, gas):
    """Insert sensor data into the database"""
    conn = get_connection()
    cur = conn.cursor()
    
    cur.execute("""
        INSERT INTO sensor_data (umidade, temperatura, chama, gas)
        VALUES (%s, %s, %s, %s)
    """, (umidade, temperatura, chama, gas))
    
    conn.commit()
    cur.close()
    conn.close()

def get_sensor_data(limit=1000):
    """Retrieve sensor data"""
    conn = get_connection()
    cur = conn.cursor()
    
    cur.execute(f"""
        SELECT timestamp, umidade, temperatura, chama, gas 
        FROM sensor_data 
        ORDER BY timestamp DESC 
        LIMIT {limit}
    """)
    results = cur.fetchall()
    
    cur.close()
    conn.close()
    
    return results