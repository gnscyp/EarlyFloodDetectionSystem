#!/bin/bash

echo "🧪 Testing Cloudflare Worker Endpoints"
echo "========================================"
echo ""

WORKER_URL="http://127.0.0.1:8787"

echo "1️⃣ Testing Health Endpoint..."
curl -s "$WORKER_URL/health" | jq '.'
echo ""

echo "2️⃣ Testing Arduino POST Endpoint..."
curl -s -X POST "$WORKER_URL/api/ingest" \
  -H "Content-Type: application/json" \
  -d '{
    "timestamp": "25/11/15,14:30:00+02",
    "temperature": 26.5,
    "distance": 23.5,
    "waterDetected": false,
    "flowRate": 1.2
  }' | jq '.'
echo ""

echo "3️⃣ Testing Invalid Data..."
curl -s -X POST "$WORKER_URL/api/ingest" \
  -H "Content-Type: application/json" \
  -d '{"invalid": "data"}' | jq '.'
echo ""

echo "✅ Tests complete!"
echo ""
echo "📝 To test WebSocket connection:"
echo "   1. Make sure Worker is running: npm run dev"
echo "   2. Open React app: cd ../web-app && npm run dev"
echo "   3. Open browser to http://localhost:5173"
echo "   4. Send POST request with curl (step 2 above)"
echo "   5. Watch dashboard update in real-time!"
