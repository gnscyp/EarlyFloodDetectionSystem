// Test database connection and insert
import { neon } from '@neondatabase/serverless';
import { drizzle } from 'drizzle-orm/neon-http';
import { pgTable, serial, timestamp, real, boolean } from 'drizzle-orm/pg-core';

const sensorData = pgTable('sensor_data', {
  id: serial('id').primaryKey(),
  timestamp: timestamp('timestamp', { withTimezone: true }).notNull().defaultNow(),
  temperature: real('temperature').notNull(),
  distance: real('distance'),
  waterDetected: boolean('water_detected').notNull(),
  flowRate: real('flow_rate').notNull(),
  createdAt: timestamp('created_at', { withTimezone: true }).notNull().defaultNow(),
});

// Get DATABASE_URL from .env
const DATABASE_URL = process.env.DATABASE_URL;

if (!DATABASE_URL) {
  console.error('DATABASE_URL not found in environment');
  process.exit(1);
}

console.log('Testing database connection...');
console.log('DATABASE_URL:', DATABASE_URL.substring(0, 30) + '...');

const sql = neon(DATABASE_URL);
const db = drizzle(sql, { schema: { sensorData } });

// Test insert
async function testInsert() {
  try {
    console.log('\nTesting insert...');
    const arduinoTimestamp = "25/11/17,14:30:00+02";
    console.log('Arduino timestamp:', arduinoTimestamp);
    
    // Try parsing
    const parsedDate = new Date(arduinoTimestamp);
    console.log('Parsed date:', parsedDate);
    console.log('Is valid?', !isNaN(parsedDate.getTime()));
    
    // Insert test data
    await db.insert(sensorData).values({
      timestamp: new Date(),
      temperature: 25.5,
      distance: 20.3,
      waterDetected: false,
      flowRate: 1.5,
    });
    
    console.log('✅ Insert successful!');
  } catch (error) {
    console.error('❌ Insert failed:', error);
  }
}

testInsert();
