# Water Monitoring Dashboard - React Static Web App

A real-time water sensor monitoring dashboard built with React, Vite, Tailwind CSS, and shadcn/ui. Designed to be deployed as an Azure Static Web App with Ably for realtime updates.

## Features

- ✅ Real-time sensor data visualization
- ✅ Temperature, water level, water detection, and flow rate monitoring
- ✅ Modern UI with Tailwind CSS and shadcn/ui components
- ✅ Fully static - ready for Azure Static Web Apps
- ✅ Realtime updates via Ably (3rd party service)
- ✅ TypeScript for type safety

## Architecture

```
Arduino → HTTP POST → Azure Function/Webhook → Ably → React App
```

1. Arduino POSTs sensor data to an endpoint (Azure Function or webhook)
2. Backend publishes data to Ably channel
3. React app subscribes to Ably channel for realtime updates

## Prerequisites

- Node.js 20.19+ or 22.12+
- npm or yarn
- Ably account (free tier available at https://ably.com/)

## Setup

### 1. Install Dependencies

```bash
npm install
```

### 2. Configure Environment Variables

Create a `.env` file from the example:

```bash
cp .env.example .env
```

Edit `.env` and add your Ably API key:

```env
VITE_ABLY_API_KEY=your_ably_api_key_here
```

### 3. Get Ably API Key

1. Sign up at https://ably.com/ (free tier available)
2. Create a new app
3. Copy your API key from the dashboard
4. Paste it into your `.env` file

### 4. Run Development Server

```bash
npm run dev
```

The app will be available at http://localhost:5173

## Build for Production

```bash
npm run build
```

The production build will be in the `dist/` folder.

## Deploy to Azure Static Web Apps

### Option 1: Using Azure Portal

1. Go to Azure Portal → Create Resource → Static Web App
2. Connect your GitHub repository
3. Set build configuration:
   - **App location**: `/web-app`
   - **API location**: leave empty (using Ably instead)
   - **Output location**: `dist`
4. Add environment variable in Azure:
   - **Name**: `VITE_ABLY_API_KEY`
   - **Value**: Your Ably API key

### Option 2: Using Azure CLI

```bash
# Login to Azure
az login

# Create Static Web App
az staticwebapp create \
  --name water-monitoring-dashboard \
  --resource-group your-resource-group \
  --source https://github.com/your-username/your-repo \
  --location "East US 2" \
  --branch main \
  --app-location "/web-app" \
  --output-location "dist" \
  --login-with-github

# Add environment variable
az staticwebapp appsettings set \
  --name water-monitoring-dashboard \
  --setting-names VITE_ABLY_API_KEY=your_ably_api_key
```

## Backend Integration (Azure Function)

Create an Azure Function to receive Arduino data and publish to Ably:

```javascript
// Azure Function (Node.js)
const Ably = require('ably');

module.exports = async function (context, req) {
    const ably = new Ably.Realtime(process.env.ABLY_API_KEY);
    const channel = ably.channels.get('sensor-data');
    
    // Publish sensor data to Ably
    await channel.publish('update', req.body);
    
    context.res = {
        status: 200,
        body: { message: 'Data published successfully' }
    };
};
```

Update your Arduino to POST to this Azure Function endpoint.

## Project Structure

```
web-app/
├── src/
│   ├── components/
│   │   ├── Dashboard.tsx      # Main dashboard component
│   │   └── ui/
│   │       └── card.tsx        # shadcn Card component
│   ├── hooks/
│   │   └── useRealtimeSensorData.ts  # Ably integration hook
│   ├── lib/
│   │   └── utils.ts           # Utility functions
│   ├── App.tsx
│   ├── main.tsx
│   └── index.css              # Tailwind + shadcn styles
├── .env.example
├── tailwind.config.js
├── vite.config.ts
└── package.json
```

## Sensor Data Format

The app expects sensor data in this format:

```json
{
  "timestamp": "25/11/13,15:30:45+08",
  "temperature": 26.06,
  "distance": 25.0,
  "waterDetected": false,
  "flowRate": 0.52
}
```

## Troubleshooting

### "Ably API key not configured" Error

Make sure you've:
1. Created a `.env` file
2. Added `VITE_ABLY_API_KEY=your_key`
3. Restarted the dev server

### Not receiving realtime updates

1. Check Ably dashboard for connection status
2. Verify your backend is publishing to channel `sensor-data`
3. Check browser console for connection errors

## Future Enhancements

- [ ] Historical data visualization with charts
- [ ] Database integration for data persistence
- [ ] Email/SMS alerts for abnormal readings
- [ ] User authentication
- [ ] Multiple sensor support

## License

MIT
