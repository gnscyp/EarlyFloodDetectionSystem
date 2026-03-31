import { useEffect, useState, useRef } from 'react';
import type { SensorData, DataPoint } from './useRealtimeSensorData';

// 1 hour of data at 30-second intervals (120 data points)
const MAX_HISTORY_LENGTH = 120;

// Generate realistic sensor values with gradual, smooth changes
function generateTemperature(time: number): number {
  // Simulate temperature slowly fluctuating between 21-25°C (realistic room/water temp)
  // Very slow sine wave for gradual daily temperature variation
  const slowCycle = Math.sin(time / 300) * 2; // ±2°C over longer period
  const microVariation = Math.sin(time / 50) * 0.3; // Small fluctuations
  const noise = (Math.random() - 0.5) * 0.2; // Minimal random noise
  return 23 + slowCycle + microVariation + noise;
}

function generateDistance(time: number): number {
  // Simulate water level gradually changing between 80-120cm
  // Slow filling/draining pattern
  const slowCycle = Math.sin(time / 400) * 15; // ±15cm slow variation
  const mediumCycle = Math.sin(time / 100) * 5; // ±5cm medium variation
  const noise = (Math.random() - 0.5) * 1; // Minimal noise
  return 100 + slowCycle + mediumCycle + noise;
}

function generateFlowRate(time: number): number {
  // Simulate flow rate with gradual changes between 4-8 L/min
  const slowCycle = Math.sin(time / 250) * 1.5; // ±1.5 L/min slow variation
  const mediumCycle = Math.sin(time / 80) * 0.8; // ±0.8 L/min medium variation
  const noise = (Math.random() - 0.5) * 0.3; // Minimal noise
  return Math.max(0, 6 + slowCycle + mediumCycle + noise);
}

function generateWaterDetection(time: number): boolean {
  // Simulate water detection with more variation but stable periods
  // Create periods where water is detected and periods where it's dry
  const slowCycle = Math.sin(time / 200); // Slow cycle for on/off periods
  const mediumCycle = Math.sin(time / 80); // Medium variation
  
  // Detect water when combined cycles are above threshold
  // This creates realistic on/off periods
  return (slowCycle + mediumCycle * 0.5) > 0.3;
}

// Initialize historical data
function initializeHistoricalData() {
  const now = Date.now();
  const initialTemp: DataPoint[] = [];
  const initialDist: DataPoint[] = [];
  const initialFlow: DataPoint[] = [];
  const initialWater: DataPoint[] = [];

  // Generate initial data points (past 1 hour, one every 30 seconds)
  // Use consistent time index starting from 0 and incrementing
  for (let i = 0; i < MAX_HISTORY_LENGTH; i++) {
    const time = now - (MAX_HISTORY_LENGTH - i) * 30000; // 30 seconds apart
    const timestamp = new Date(time).toLocaleTimeString();
    
    // Use consistent index-based time for smooth progression
    const timeIndex = i;

    initialTemp.push({ 
      x: timestamp, 
      y: generateTemperature(timeIndex) 
    });
    
    initialDist.push({ 
      x: timestamp, 
      y: generateDistance(timeIndex) 
    });
    
    initialFlow.push({ 
      x: timestamp, 
      y: generateFlowRate(timeIndex) 
    });
    
    initialWater.push({ 
      x: timestamp, 
      y: generateWaterDetection(timeIndex) ? 1 : 0 
    });
  }

  return { initialTemp, initialDist, initialFlow, initialWater };
}

export function useMockSensorData() {
  // Initialize historical data using lazy state initialization
  const [temperatureHistory, setTemperatureHistory] = useState<DataPoint[]>(() => {
    const { initialTemp } = initializeHistoricalData();
    return initialTemp;
  });
  
  const [distanceHistory, setDistanceHistory] = useState<DataPoint[]>(() => {
    const { initialDist } = initializeHistoricalData();
    return initialDist;
  });
  
  const [flowRateHistory, setFlowRateHistory] = useState<DataPoint[]>(() => {
    const { initialFlow } = initializeHistoricalData();
    return initialFlow;
  });
  
  const [waterDetectionHistory, setWaterDetectionHistory] = useState<DataPoint[]>(() => {
    const { initialWater } = initializeHistoricalData();
    return initialWater;
  });

  const [sensorData, setSensorData] = useState<SensorData>(() => {
    const { initialTemp, initialDist, initialFlow, initialWater } = initializeHistoricalData();
    return {
      timestamp: new Date().toISOString(),
      temperature: initialTemp[initialTemp.length - 1].y,
      distance: initialDist[initialDist.length - 1].y,
      waterDetected: initialWater[initialWater.length - 1].y === 1,
      flowRate: initialFlow[initialFlow.length - 1].y
    };
  });

  // Use ref for continuous time counter (starts after initial 120 points)
  const timeCounterRef = useRef(MAX_HISTORY_LENGTH);

  // Update data every 30 seconds
  useEffect(() => {
    const interval = setInterval(() => {
      const timestamp = new Date().toLocaleTimeString();

      // Use incrementing counter for smooth, continuous patterns
      const currentTime = timeCounterRef.current;
      timeCounterRef.current += 1;

      const newTemp = generateTemperature(currentTime);
      const newDist = generateDistance(currentTime);
      const newFlow = generateFlowRate(currentTime);
      const newWater = generateWaterDetection(currentTime);

      // Update current sensor data
      setSensorData({
        timestamp: new Date().toISOString(),
        temperature: newTemp,
        distance: newDist,
        waterDetected: newWater,
        flowRate: newFlow
      });

      // Update histories (keep last 120 points for 1 hour)
      setTemperatureHistory(prev => {
        const updated = [...prev, { x: timestamp, y: newTemp }];
        return updated.slice(-MAX_HISTORY_LENGTH);
      });

      setDistanceHistory(prev => {
        const updated = [...prev, { x: timestamp, y: newDist }];
        return updated.slice(-MAX_HISTORY_LENGTH);
      });

      setFlowRateHistory(prev => {
        const updated = [...prev, { x: timestamp, y: newFlow }];
        return updated.slice(-MAX_HISTORY_LENGTH);
      });

      setWaterDetectionHistory(prev => {
        const updated = [...prev, { x: timestamp, y: newWater ? 1 : 0 }];
        return updated.slice(-MAX_HISTORY_LENGTH);
      });

    }, 30000); // Update every 30 seconds

    return () => clearInterval(interval);
  }, []);

  return {
    sensorData,
    isConnected: true, // Always show as connected in mock mode
    error: null,
    isLoading: false,
    temperatureHistory,
    distanceHistory,
    flowRateHistory,
    waterDetectionHistory
  };
}
