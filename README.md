# Arduino Water Monitoring System

Real-time water monitoring dashboard with Arduino sensors, Cloudflare Workers, and React.

## Architecture

```
Arduino (SIM900 GSM) 
    → HTTP POST (JSON sensor data)
    → Cloudflare Worker (/api/ingest)
    → PostgreSQL (Neon Database - persistent storage)
    → Durable Object (WebSocket broadcast)
    → React Dashboard (real-time updates + charts)
```

## Features

- **Temperature Monitoring** - DS18B20 sensor
- **Water Level** - Ultrasonic distance sensor
- **Water Detection** - Grove water sensor
- **Flow Rate** - YF-S201 flow sensor
- **Real-time Dashboard** - WebSocket updates with animated charts
- **Data Persistence** - PostgreSQL database with Drizzle ORM
- **Historical Data** - 20-point sliding window charts
- **Visual Feedback** - Color-coded flash animations
- **GSM Connectivity** - SIM900 module with GPRS

## Setup

### 1. Install Dependencies

```bash
# Install Wrangler CLI
npm install -g wrangler

# Install Worker dependencies
cd cloudflare-worker
npm install

# Install React app dependencies
cd ../web-app
npm install
```

### 2. Deploy to Cloudflare

**Create Neon Database:**

1. Go to [Neon Console](https://console.neon.tech)
2. Create a new project
3. Copy your connection string

**Login to your Cloudflare account:**

```bash
wrangler logout
wrangler login
```

**Configure database:**

```bash
cd cloudflare-worker
cp .env.example .env
# Edit .env and add your DATABASE_URL
```

**Set up database schema:**

```bash
npm run db:push
```

**Add database secret to Cloudflare:**

```bash
npx wrangler secret put DATABASE_URL
# Paste your Neon connection string when prompted
```

**Deploy Worker:**

```bash
npm run deploy
```

Copy the Worker URL (e.g., `https://water-sensor-worker.YOUR-SUBDOMAIN.workers.dev`)

**Update React app environment:**

```bash
cd ../web-app
echo "VITE_WS_URL=wss://water-sensor-worker.YOUR-SUBDOMAIN.workers.dev/ws" > .env
```

**Build and deploy React app:**

```bash
npm run build
npx wrangler pages deploy dist --project-name=sensor-dashboard
```

Copy the Pages URL.

### 3. Update Arduino Code

In `final-working-HTTP.cpp`, update the Worker URL:

```cpp
const char* url = "https://water-sensor-worker.YOUR-SUBDOMAIN.workers.dev/api/ingest";
```

Upload the code to your Arduino.

## Testing

**Test Worker endpoint:**

```bash
curl -X POST https://water-sensor-worker.YOUR-SUBDOMAIN.workers.dev/api/ingest \
  -H "Content-Type: application/json" \
  -d '{
    "timestamp": "25/11/17,14:30:00+02",
    "temperature": 25.5,
    "distance": 20.3,
    "waterDetected": false,
    "flowRate": 1.5
  }'
```

**View Worker logs:**

```bash
cd cloudflare-worker
npm run tail
```

**Access Dashboard:**

Open your Pages URL in a browser. You should see:

- Loading indicator while fetching historical data from database
- Green "Connected" indicator (WebSocket connected)
- Latest sensor values displayed in cards
- Animated line charts showing historical trends (last 20 readings from database)
- Color-coded flash effects when new real-time values arrive
- Charts automatically update with new data via WebSocket

## Local Development

**Set up database (one-time):**

```bash
cd cloudflare-worker
cp .env.example .env
# Edit .env and add your Neon DATABASE_URL
npm run db:push
```

**Terminal 1 - Worker:**

```bash
cd cloudflare-worker
npm run dev
# Runs on http://localhost:8787
```

**Terminal 2 - React App:**

```bash
cd web-app
echo "VITE_WS_URL=ws://localhost:8787/ws" > .env
npm run dev
# Runs on http://localhost:5173
```

**Terminal 3 - Test:**

```bash
curl -X POST http://localhost:8787/api/ingest \
  -H "Content-Type: application/json" \
  -d '{"timestamp":"25/11/17,14:30:00+02","temperature":25.5,"distance":20.3,"waterDetected":false,"flowRate":1.5}'
```

## Switching Cloudflare Accounts

To move your deployment to a different Cloudflare account:

**1. Login to new account:**

```bash
wrangler logout
wrangler login
```

**2. Update Worker configuration:**

Edit `cloudflare-worker/wrangler.toml` and add your account ID:

```toml
account_id = "your-new-account-id"
```

Get account ID from `wrangler whoami`.

**3. Redeploy everything:**

```bash
# Deploy Worker
cd cloudflare-worker
npm run deploy

# Update React app with new Worker URL
cd ../web-app
echo "VITE_WS_URL=wss://water-sensor-worker.NEW-SUBDOMAIN.workers.dev/ws" > .env

# Deploy Pages
npm run build
npx wrangler pages deploy dist --project-name=sensor-dashboard
```

**4. Update Arduino code** with the new Worker URL.

## Project Structure

```
├── cloudflare-worker/          # Serverless backend
│   ├── src/
│   │   ├── index.ts           # Worker + Durable Object
│   │   └── db/
│   │       ├── schema.ts      # Drizzle schema (sensor_data table)
│   │       └── index.ts       # Database connection
│   ├── drizzle/               # Migration files
│   ├── drizzle.config.ts      # Drizzle ORM config
│   ├── wrangler.toml          # Cloudflare config
│   ├── .env.example           # Database URL template
│   ├── DATABASE.md            # Database setup guide
│   └── package.json
├── web-app/                   # React dashboard
│   ├── src/
│   │   ├── components/
│   │   │   └── Dashboard.tsx  # Main UI with Nivo charts
│   │   └── hooks/
│   │       └── useRealtimeSensorData.ts  # WebSocket + history
│   ├── .env                   # WebSocket URL
│   └── package.json
└── final-working-HTTP.cpp     # Arduino code
```

## Worker Endpoints

| Endpoint | Method | Purpose |
|----------|--------|---------|
| `/health` | GET | Health check |
| `/` or `/api/ingest` | POST | Arduino sensor data (saves to DB + broadcasts) |
| `/api/latest` | GET | Get most recent sensor reading from database |
| `/api/history` | GET | Get last 20 sensor readings for charts |
| `/ws` | WebSocket | React dashboard connection |

## Database

**Tech Stack:**
- **Drizzle ORM** - Type-safe database queries
- **Neon PostgreSQL** - Serverless PostgreSQL database
- **Schema:** `sensor_data` table with indexes on `timestamp` and `created_at`

**Management Scripts:**
```bash
cd cloudflare-worker
npm run db:generate  # Generate migrations
npm run db:migrate   # Apply migrations
npm run db:push      # Push schema directly
npm run db:studio    # Visual database manager
```

See [DATABASE.md](cloudflare-worker/DATABASE.md) for detailed setup instructions.

## Cloudflare Free Tier

- ✅ 100,000 Worker requests/day
- ✅ 10M Durable Object requests/month
- ✅ Unlimited Pages hosting
- ✅ Unlimited bandwidth

**Estimated usage:** ~2,880 requests/day (30-second Arduino interval)

**Cost:** $0/month (Workers & Pages) + Neon free tier (3 GB storage)

## Troubleshooting

**Dashboard shows "Disconnected":**

- Verify `.env` file exists with correct WebSocket URL
- Use `wss://` for production, `ws://` for local
- Rebuild: `npm run build`

**Worker deployment fails:**

- Run `wrangler whoami` to verify authentication
- Check `account_id` in `wrangler.toml`
- Ensure using SQLite Durable Objects: `new_sqlite_classes`

**Arduino POST fails:**

- Verify URL includes `/api/ingest` endpoint
- Check JSON format matches expected structure
- View Worker logs: `npm run tail`

**Database connection errors:**

- Verify `DATABASE_URL` is set correctly (local: `.env`, production: `wrangler secret`)
- Check Neon database is active in [Neon Console](https://console.neon.tech)
- Run `npm run db:push` to ensure tables exist
- View detailed troubleshooting in [DATABASE.md](cloudflare-worker/DATABASE.md)

## License

MIT
