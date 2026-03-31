# ��� Quick Start Guide

## What You Have

A fully functional React dashboard for monitoring Arduino water sensors in real-time!

### Stack
- **React 18** + **TypeScript** 
- **Vite** (fast bundler)
- **Tailwind CSS** (styling)
- **shadcn/ui** (beautiful components)
- **Ably** (realtime messaging)
- **Azure Static Web Apps** ready

## Get Started in 3 Steps

### 1️⃣ Install Dependencies
```bash
cd web-app
npm install
```

### 2️⃣ Configure Ably (Free)
```bash
# Copy environment file
cp .env.example .env

# Get your free Ably API key:
# 1. Go to https://ably.com/
# 2. Sign up (free tier: 6M messages/month)
# 3. Create an app
# 4. Copy API key

# Edit .env and paste your key:
VITE_ABLY_API_KEY=your_key_here
```

### 3️⃣ Run Development Server
```bash
npm run dev
```

Visit http://localhost:5173 ���

## Next: Connect Arduino

Your Arduino currently POSTs to webhook.site. To enable realtime updates:

### Option A: Use Azure Function (Recommended)

Create an Azure Function that receives Arduino POST and publishes to Ably:

```javascript
const Ably = require('ably');

module.exports = async function (context, req) {
    const client = new Ably.Realtime(process.env.ABLY_API_KEY);
    const channel = client.channels.get('sensor-data');
    
    await channel.publish('update', req.body);
    
    context.res = { status: 200, body: 'OK' };
};
```

Update Arduino to POST to your Azure Function URL.

### Option B: Quick Test with Ably REST API

You can publish test data directly to Ably:

```bash
curl -X POST https://rest.ably.io/channels/sensor-data/messages \
  -u "YOUR_ABLY_API_KEY" \
  -H "Content-Type: application/json" \
  -d '{
    "name": "update",
    "data": {
      "timestamp": "25/11/14,10:30:00+08",
      "temperature": 26.5,
      "distance": 25.0,
      "waterDetected": false,
      "flowRate": 0.52
    }
  }'
```

## Deploy to Azure

```bash
# Build
npm run build

# The dist/ folder is ready to deploy to Azure Static Web Apps
# See README_SETUP.md for full deployment instructions
```

## File Structure

```
web-app/
├── src/
│   ├── components/
│   │   ├── Dashboard.tsx           ← Main UI
│   │   └── ui/card.tsx             ← shadcn Card
│   ├── hooks/
│   │   └── useRealtimeSensorData.ts ← Ably integration
│   ├── lib/utils.ts
│   ├── App.tsx
│   └── index.css                   ← Tailwind styles
├── .env                            ← Your Ably key
├── README_SETUP.md                 ← Full documentation
└── package.json
```

## Troubleshooting

**Not seeing data?**
1. Check `.env` file has correct Ably API key
2. Restart dev server (`npm run dev`)
3. Check browser console for errors
4. Verify Arduino is POSTing to endpoint that publishes to Ably

**Need Help?**
- See `README_SETUP.md` for detailed docs
- Check Ably dashboard for connection status
- Arduino should POST JSON matching format in `SensorData` interface

---

**You're all set!** ��� The dashboard will automatically update when sensor data arrives through Ably.
