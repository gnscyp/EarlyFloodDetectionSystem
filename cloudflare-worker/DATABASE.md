# PostgreSQL Database Setup with Drizzle ORM

This project uses Drizzle ORM with Neon PostgreSQL database for storing water sensor data.

## Setup Instructions

### 1. Create Neon Database

1. Go to [Neon Console](https://console.neon.tech)
2. Create a new project
3. Copy your connection string (it will look like: `postgresql://user:password@host/database?sslmode=require`)

### 2. Configure Environment Variables

**For local development:**
```bash
# Create .env file
cp .env.example .env

# Edit .env and add your Neon database URL
DATABASE_URL=postgresql://your_neon_connection_string
```

**For Cloudflare Workers (production):**
```bash
# Add secret to Cloudflare
npx wrangler secret put DATABASE_URL
# Paste your Neon connection string when prompted
```

### 3. Generate and Run Migrations

```bash
# Generate migration files from schema
npm run db:generate

# Apply migrations to database (creates tables)
npm run db:migrate

# Or push schema directly without migration files (for development)
npm run db:push
```

### 4. Optional: Drizzle Studio

View and manage your database with Drizzle Studio:
```bash
npm run db:studio
```

This opens a web interface at `https://local.drizzle.studio`

## Database Schema

### `sensor_data` Table

| Column | Type | Description |
|--------|------|-------------|
| `id` | serial | Primary key (auto-increment) |
| `timestamp` | timestamp with timezone | Timestamp from Arduino sensor reading |
| `temperature` | real | Temperature in Celsius |
| `distance` | real | Water level distance (nullable) |
| `water_detected` | boolean | Water detection sensor status |
| `flow_rate` | real | Flow rate in L/min |
| `created_at` | timestamp with timezone | Record creation time (auto-generated) |

**Indexes:**
- `timestamp_idx` on `timestamp` column
- `created_at_idx` on `created_at` column

## NPM Scripts

- `npm run db:generate` - Generate migration files from schema changes
- `npm run db:migrate` - Apply migrations to database
- `npm run db:push` - Push schema directly (skip migration files)
- `npm run db:studio` - Open Drizzle Studio UI

## Usage in Code

```typescript
import { createDb, schema } from './db';

// Create database connection
const db = createDb(env.DATABASE_URL);

// Insert sensor data
await db.insert(schema.sensorData).values({
  timestamp: new Date(),
  temperature: 25.5,
  distance: 100.2,
  waterDetected: false,
  flowRate: 1.5,
});

// Query sensor data
const recentData = await db
  .select()
  .from(schema.sensorData)
  .orderBy(desc(schema.sensorData.timestamp))
  .limit(10);
```

## Troubleshooting

**"Could not connect to database"**
- Verify your `DATABASE_URL` is correct
- Ensure your IP is allowed in Neon dashboard (Neon allows all IPs by default)

**"Table does not exist"**
- Run `npm run db:push` or `npm run db:migrate` to create tables

**Migration errors**
- Delete the `drizzle` folder and regenerate migrations with `npm run db:generate`
