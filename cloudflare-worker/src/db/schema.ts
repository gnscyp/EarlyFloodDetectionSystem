import { pgTable, serial, timestamp, real, boolean, index } from 'drizzle-orm/pg-core';

export const sensorData = pgTable('sensor_data', {
  id: serial('id').primaryKey(),
  timestamp: timestamp('timestamp', { withTimezone: true }).notNull().defaultNow(),
  temperature: real('temperature').notNull(),
  distance: real('distance'),
  waterDetected: boolean('water_detected').notNull(),
  flowRate: real('flow_rate').notNull(),
  createdAt: timestamp('created_at', { withTimezone: true }).notNull().defaultNow(),
}, (table) => ({
  timestampIdx: index('timestamp_idx').on(table.timestamp),
  createdAtIdx: index('created_at_idx').on(table.createdAt),
}));

export type SensorData = typeof sensorData.$inferSelect;
export type NewSensorData = typeof sensorData.$inferInsert;
