import { createDb, schema } from './db';
import { desc } from 'drizzle-orm';

// Durable Object for managing WebSocket connections
export class SensorConnectionManager {
  state: DurableObjectState;
  sessions: Set<WebSocket>;

  constructor(state: DurableObjectState) {
    this.state = state;
    this.sessions = new Set();
  }

  async fetch(request: Request): Promise<Response> {
    // Handle WebSocket upgrade
    if (request.headers.get('Upgrade') === 'websocket') {
      const pair = new WebSocketPair();
      const [client, server] = Object.values(pair);

      this.handleWebSocket(server);

      return new Response(null, {
        status: 101,
        webSocket: client,
      });
    }

    // Handle sensor data broadcast from Worker
    if (request.method === 'POST') {
      const data = await request.json();
      this.broadcast(data);
      return new Response('Broadcast successful', { status: 200 });
    }

    return new Response('Expected WebSocket or POST', { status: 400 });
  }

  handleWebSocket(ws: WebSocket) {
    ws.accept();
    this.sessions.add(ws);

    console.log(`New WebSocket connection. Total connections: ${this.sessions.size}`);

    ws.addEventListener('close', () => {
      this.sessions.delete(ws);
      console.log(`WebSocket closed. Remaining connections: ${this.sessions.size}`);
    });

    ws.addEventListener('error', (err) => {
      console.error('WebSocket error:', err);
      this.sessions.delete(ws);
    });
  }

  broadcast(data: any) {
    const message = JSON.stringify(data);
    console.log(`Broadcasting to ${this.sessions.size} clients:`, message);

    for (const ws of this.sessions) {
      try {
        ws.send(message);
      } catch (err) {
        console.error('Error sending to client:', err);
        this.sessions.delete(ws);
      }
    }
  }
}

// Main Worker
export default {
  async fetch(request: Request, env: Env): Promise<Response> {
    const url = new URL(request.url);

    // CORS headers for all responses
    const corsHeaders = {
      'Access-Control-Allow-Origin': '*',
      'Access-Control-Allow-Methods': 'GET, POST, OPTIONS',
      'Access-Control-Allow-Headers': 'Content-Type',
    };

    // Handle CORS preflight
    if (request.method === 'OPTIONS') {
      return new Response(null, { headers: corsHeaders });
    }

    // WebSocket endpoint for React app
    if (url.pathname === '/ws') {
      // Get Durable Object instance
      const id = env.SENSOR_CONNECTIONS.idFromName('global');
      const obj = env.SENSOR_CONNECTIONS.get(id);
      return obj.fetch(request);
    }

    // Arduino POST endpoint - accepts at both root and /api/ingest for compatibility
    if ((url.pathname === '/' || url.pathname === '/api/ingest') && request.method === 'POST') {
      try {
        const sensorData = await request.json() as SensorData;

        // Validate data
        if (!sensorData || typeof sensorData.temperature === 'undefined') {
          return new Response(
            JSON.stringify({ error: 'Invalid sensor data' }),
            { 
              status: 400, 
              headers: { ...corsHeaders, 'Content-Type': 'application/json' } 
            }
          );
        }

        console.log('Received sensor data from Arduino:', sensorData);

        // Save to PostgreSQL database
        try {
          const db = createDb(env.DATABASE_URL);
          
          // Parse Arduino timestamp format: "25/11/17,14:30:00+02"
          // Convert to ISO format for proper PostgreSQL timestamp
          let parsedTimestamp: Date;
          try {
            // Try to use the provided timestamp, fallback to current time if parsing fails
            parsedTimestamp = new Date(sensorData.timestamp);
            if (isNaN(parsedTimestamp.getTime())) {
              console.log('Invalid timestamp format, using current time');
              parsedTimestamp = new Date();
            }
          } catch {
            console.log('Error parsing timestamp, using current time');
            parsedTimestamp = new Date();
          }
          
          await db.insert(schema.sensorData).values({
            timestamp: parsedTimestamp,
            temperature: sensorData.temperature,
            distance: sensorData.distance,
            waterDetected: sensorData.waterDetected,
            flowRate: sensorData.flowRate,
          });
          console.log('Sensor data saved to database');
        } catch (dbError) {
          console.error('Database error:', dbError);
          // Don't fail the request if DB insert fails, still broadcast
        }

        // Broadcast to all connected WebSocket clients via Durable Object
        const id = env.SENSOR_CONNECTIONS.idFromName('global');
        const obj = env.SENSOR_CONNECTIONS.get(id);
        await obj.fetch(new Request('http://internal/broadcast', {
          method: 'POST',
          body: JSON.stringify(sensorData),
          headers: { 'Content-Type': 'application/json' },
        }));

        return new Response(
          JSON.stringify({ 
            message: 'Data received and broadcast',
            timestamp: new Date().toISOString()
          }),
          { 
            status: 200,
            headers: { ...corsHeaders, 'Content-Type': 'application/json' }
          }
        );
      } catch (error) {
        console.error('Error processing sensor data:', error);
        return new Response(
          JSON.stringify({ error: 'Internal server error' }),
          { 
            status: 500,
            headers: { ...corsHeaders, 'Content-Type': 'application/json' }
          }
        );
      }
    }

    // Get latest sensor data endpoint
    if (url.pathname === '/api/latest' && request.method === 'GET') {
      try {
        const db = createDb(env.DATABASE_URL);
        const latestData = await db
          .select()
          .from(schema.sensorData)
          .orderBy(desc(schema.sensorData.timestamp))
          .limit(1);

        if (latestData.length === 0) {
          return new Response(
            JSON.stringify({ error: 'No data available' }),
            { status: 404, headers: { ...corsHeaders, 'Content-Type': 'application/json' } }
          );
        }

        return new Response(
          JSON.stringify(latestData[0]),
          { headers: { ...corsHeaders, 'Content-Type': 'application/json' } }
        );
      } catch (error) {
        console.error('Error fetching latest data:', error);
        return new Response(
          JSON.stringify({ error: 'Internal server error' }),
          { status: 500, headers: { ...corsHeaders, 'Content-Type': 'application/json' } }
        );
      }
    }

    // Get historical sensor data endpoint (last 20 records)
    if (url.pathname === '/api/history' && request.method === 'GET') {
      try {
        const db = createDb(env.DATABASE_URL);
        const historicalData = await db
          .select()
          .from(schema.sensorData)
          .orderBy(desc(schema.sensorData.timestamp))
          .limit(20);

        return new Response(
          JSON.stringify(historicalData),
          { headers: { ...corsHeaders, 'Content-Type': 'application/json' } }
        );
      } catch (error) {
        console.error('Error fetching historical data:', error);
        return new Response(
          JSON.stringify({ error: 'Internal server error' }),
          { status: 500, headers: { ...corsHeaders, 'Content-Type': 'application/json' } }
        );
      }
    }

    // Health check endpoint
    if (url.pathname === '/health') {
      return new Response(
        JSON.stringify({ status: 'ok', timestamp: new Date().toISOString() }),
        { headers: { ...corsHeaders, 'Content-Type': 'application/json' } }
      );
    }

    return new Response('Not Found', { status: 404, headers: corsHeaders });
  },
};

// TypeScript types
interface Env {
  SENSOR_CONNECTIONS: DurableObjectNamespace;
  DATABASE_URL: string;
}

interface SensorData {
  timestamp: string;
  temperature: number;
  distance: number | null;
  waterDetected: boolean;
  flowRate: number;
}
