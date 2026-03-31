import { AlertCircle, Droplet, Gauge, Thermometer, Waves } from 'lucide-react';
import { useRealtimeSensorData } from '../hooks/useRealtimeSensorData';
import { useMockSensorData } from '../hooks/useMockSensorData';
import { useEffect, useState, useRef } from 'react';
import { ResponsiveLine } from '@nivo/line';

// MOCK DATA - Set to true to simulate data changing every 30 seconds
const USE_MOCK_DATA = true;

export function Dashboard() {
  // Use mock data or real data based on flag
  const realData = useRealtimeSensorData();
  const mockData = useMockSensorData();
  
  const { 
    sensorData, 
    isConnected, 
    error,
    isLoading,
    temperatureHistory,
    distanceHistory,
    flowRateHistory,
    waterDetectionHistory
  } = USE_MOCK_DATA ? mockData : realData;
  const [flashingCards, setFlashingCards] = useState<Set<string>>(new Set());
  const [flashingCharts, setFlashingCharts] = useState<Set<string>>(new Set());
  const prevSensorDataRef = useRef(sensorData);

  // Track when sensor values change and trigger flash animation
  useEffect(() => {
    if (!sensorData) return;

    const prevData = prevSensorDataRef.current;
    
    // Only flash if data actually changed
    if (prevData && 
        prevData.temperature === sensorData.temperature &&
        prevData.distance === sensorData.distance &&
        prevData.waterDetected === sensorData.waterDetected &&
        prevData.flowRate === sensorData.flowRate) {
      return;
    }

    const changedCards = new Set<string>();
    const changedCharts = new Set<string>();
    
    // Check which specific values changed
    if (!prevData || prevData.temperature !== sensorData.temperature) {
      changedCards.add('temperature');
      changedCharts.add('temperature');
    }
    if (!prevData || prevData.distance !== sensorData.distance) {
      changedCards.add('distance');
      changedCharts.add('distance');
    }
    if (!prevData || prevData.waterDetected !== sensorData.waterDetected) {
      changedCards.add('water');
      changedCharts.add('water');
    }
    if (!prevData || prevData.flowRate !== sensorData.flowRate) {
      changedCards.add('flow');
      changedCharts.add('flow');
    }

    if (changedCards.size > 0) {
      // Defer state update to avoid synchronous setState in effect
      queueMicrotask(() => {
        setFlashingCards(changedCards);
        setFlashingCharts(changedCharts);

        // Remove flash effect after animation completes
        setTimeout(() => {
          setFlashingCards(new Set());
          setFlashingCharts(new Set());
        }, 600);
      });

      // Update ref for next comparison
      prevSensorDataRef.current = sensorData;
    }
  }, [sensorData]);

  // Sample data to reduce visual clutter on x-axis (show every 3rd point = 40 points total)
  const sampledTemperatureHistory = temperatureHistory.filter((_, index) => index % 3 === 0);
  const sampledDistanceHistory = distanceHistory.filter((_, index) => index % 3 === 0);
  const sampledFlowRateHistory = flowRateHistory.filter((_, index) => index % 3 === 0);
  const sampledWaterDetectionHistory = waterDetectionHistory.filter((_, index) => index % 3 === 0);

  if (isLoading) {
    return (
      <div className="min-h-screen bg-gray-50 flex items-center justify-center">
        <div className="text-center">
          <div className="inline-block animate-spin rounded-full h-12 w-12 border-b-2 border-blue-600 mb-4"></div>
          <p className="text-gray-600">Loading sensor data...</p>
        </div>
      </div>
    );
  }

  return (
    <div className="min-h-screen bg-gray-50 p-3 sm:p-6 md:p-8">
      <div className="max-w-[1600px] mx-auto">
        <div className="mb-4 sm:mb-6 md:mb-8">
          <h1 className="text-2xl sm:text-3xl md:text-4xl font-bold mb-2 text-gray-900">Water Monitoring Dashboard</h1>
          <div className="flex items-center gap-2">
            <div className={`w-3 h-3 rounded-full ${isConnected ? 'bg-green-500' : 'bg-red-500'}`} />
            <span className="text-xs sm:text-sm text-gray-600">
              {isConnected ? 'Connected' : 'Disconnected'}
            </span>
          </div>
        </div>

        {error && (
          <div className="mb-4 sm:mb-6 p-3 sm:p-4 bg-red-50 border border-red-200 rounded-lg flex items-center gap-2">
            <AlertCircle className="h-4 w-4 sm:h-5 sm:w-5 text-red-600" />
            <p className="text-xs sm:text-sm text-red-600">{error}</p>
          </div>
        )}

        <div className="grid grid-cols-2 lg:grid-cols-4 gap-3 sm:gap-4 md:gap-6">
          {/* Temperature Card */}
          <div className={`rounded-lg border border-gray-200 bg-white transition-shadow duration-300 ${
            flashingCards.has('temperature') ? 'shadow-lg shadow-orange-500/50' : 'shadow-sm'
          }`}>
            <div className="flex flex-row items-center justify-between p-3 sm:p-4 md:p-6 pb-1 sm:pb-2">
              <h3 className="text-xs sm:text-sm font-medium text-gray-700">Temperature</h3>
              <Thermometer className="h-3 w-3 sm:h-4 sm:w-4 text-orange-500" />
            </div>
            <div className="p-3 sm:p-4 md:p-6 pt-0">
              <div className="text-lg sm:text-xl md:text-2xl font-bold text-gray-900">
                {sensorData?.temperature.toFixed(2) ?? '--'}°C
              </div>
            </div>
          </div>

          {/* Water Level Card */}
          <div className={`rounded-lg border border-gray-200 bg-white transition-shadow duration-300 ${
            flashingCards.has('distance') ? 'shadow-lg shadow-blue-500/50' : 'shadow-sm'
          }`}>
            <div className="flex flex-row items-center justify-between p-3 sm:p-4 md:p-6 pb-1 sm:pb-2">
              <h3 className="text-xs sm:text-sm font-medium text-gray-700">Water Level</h3>
              <Waves className="h-3 w-3 sm:h-4 sm:w-4 text-blue-500" />
            </div>
            <div className="p-3 sm:p-4 md:p-6 pt-0">
              <div className="text-lg sm:text-xl md:text-2xl font-bold text-gray-900">
                {sensorData?.distance !== null && sensorData?.distance !== undefined 
                  ? sensorData.distance.toFixed(1) 
                  : '--'} cm
              </div>
            </div>
          </div>

          {/* Water Detection Card */}
          <div className={`rounded-lg border transition-shadow duration-300 ${sensorData?.waterDetected ? 'border-blue-500 bg-blue-50' : 'border-gray-200 bg-white'} ${
            flashingCards.has('water') ? 'shadow-lg shadow-cyan-500/50' : 'shadow-sm'
          }`}>
            <div className="flex flex-row items-center justify-between p-3 sm:p-4 md:p-6 pb-1 sm:pb-2">
              <h3 className="text-xs sm:text-sm font-medium text-gray-700">Water Detection</h3>
              <Droplet className="h-3 w-3 sm:h-4 sm:w-4 text-cyan-500" />
            </div>
            <div className="p-3 sm:p-4 md:p-6 pt-0">
              <div className={`text-lg sm:text-xl md:text-2xl font-bold ${sensorData?.waterDetected ? 'text-blue-700' : 'text-gray-900'}`}>
                {sensorData?.waterDetected ? 'Detected' : 'Dry'}
              </div>
            </div>
          </div>

          {/* Flow Rate Card */}
          <div className={`rounded-lg border border-gray-200 bg-white transition-shadow duration-300 ${
            flashingCards.has('flow') ? 'shadow-lg shadow-green-500/50' : 'shadow-sm'
          }`}>
            <div className="flex flex-row items-center justify-between p-3 sm:p-4 md:p-6 pb-1 sm:pb-2">
              <h3 className="text-xs sm:text-sm font-medium text-gray-700">Flow Rate</h3>
              <Gauge className="h-3 w-3 sm:h-4 sm:w-4 text-green-500" />
            </div>
            <div className="p-3 sm:p-4 md:p-6 pt-0">
              <div className="text-lg sm:text-xl md:text-2xl font-bold text-gray-900">
                {sensorData?.flowRate.toFixed(2) ?? '--'} L/min
              </div>
            </div>
          </div>
        </div>

        {/* Charts Section */}
        <div className="mt-4 sm:mt-6 md:mt-8 grid grid-cols-1 lg:grid-cols-2 gap-3 sm:gap-4 md:gap-6">
          {/* Temperature Chart */}
          <div className={`rounded-lg border border-gray-200 bg-white p-3 sm:p-4 md:p-6 transition-shadow duration-300 ${
            flashingCharts.has('temperature') ? 'shadow-lg shadow-orange-500/50' : 'shadow-sm'
          }`}>
            <h3 className="text-sm sm:text-base md:text-lg font-semibold text-gray-900 mb-2 sm:mb-3 md:mb-4 flex items-center gap-2">
              <Thermometer className="h-4 w-4 sm:h-5 sm:w-5 text-orange-500" />
              Temperature History (1 Hour)
            </h3>
            <div style={{ height: '350px' }} className="sm:h-[400px]">
              {temperatureHistory.length > 0 ? (
                <ResponsiveLine
                  data={[{ id: 'temperature', data: sampledTemperatureHistory }]}
                  margin={{ top: 20, right: 40, bottom: 85, left: 65 }}
                  xScale={{ type: 'point' }}
                  yScale={{ 
                    type: 'linear', 
                    min: 'auto', 
                    max: 'auto',
                    stacked: false,
                    nice: true
                  }}
                  axisBottom={{
                    tickRotation: -45,
                    legend: 'Time (Last Hour)',
                    legendOffset: 65,
                    legendPosition: 'middle',
                    tickValues: 4,
                    tickSize: 5,
                    tickPadding: 5
                  }}
                  axisLeft={{
                    legend: '°C',
                    legendOffset: -50,
                    legendPosition: 'middle',
                    tickSize: 5,
                    tickPadding: 5,
                    format: v => v.toFixed(1)
                  }}
                  colors={['#f97316']}
                  pointSize={6}
                  pointColor={{ theme: 'background' }}
                  pointBorderWidth={1.5}
                  pointBorderColor={{ from: 'serieColor' }}
                  useMesh={true}
                  enableGridX={false}
                  enableGridY={true}
                  gridYValues={5}
                  animate={true}
                  curve="monotoneX"
                  enableArea={true}
                  areaOpacity={0.07}
                  lineWidth={3}
                  enablePoints={true}
                  tooltip={({ point }) => (
                    <div className="bg-white px-3 py-2 shadow-lg rounded-lg border border-gray-200">
                      <div className="text-xs font-medium text-gray-900">Time: {point.data.xFormatted}</div>
                      <div className="text-xs font-semibold text-orange-600">Temperature: {Number(point.data.yFormatted).toFixed(2)}°C</div>
                    </div>
                  )}
                  theme={{
                    axis: {
                      ticks: {
                        text: { fontSize: 11, fill: '#6b7280' }
                      },
                      legend: {
                        text: { fontSize: 12, fontWeight: 600, fill: '#374151' }
                      }
                    },
                    grid: {
                      line: { stroke: '#e5e7eb', strokeWidth: 1 }
                    }
                  }}
                />
              ) : (
                <div className="flex items-center justify-center h-full text-gray-400">
                  Waiting for data...
                </div>
              )}
            </div>
          </div>

          {/* Water Detection Chart */}
          <div className={`rounded-lg border border-gray-200 bg-white p-3 sm:p-4 md:p-6 transition-shadow duration-300 ${
            flashingCharts.has('water') ? 'shadow-lg shadow-cyan-500/50' : 'shadow-sm'
          }`}>
            <h3 className="text-sm sm:text-base md:text-lg font-semibold text-gray-900 mb-2 sm:mb-3 md:mb-4 flex items-center gap-2">
              <Droplet className="h-4 w-4 sm:h-5 sm:w-5 text-cyan-500" />
              Water Detection Timeline (1 Hour)
            </h3>
            <div style={{ height: '350px' }} className="sm:h-[400px]">
              {waterDetectionHistory.length > 0 ? (
                <ResponsiveLine
                  data={[{ id: 'waterDetected', data: sampledWaterDetectionHistory }]}
                  margin={{ top: 20, right: 40, bottom: 85, left: 65 }}
                  xScale={{ type: 'point' }}
                  yScale={{ type: 'linear', min: 0, max: 1 }}
                  axisBottom={{
                    tickRotation: -45,
                    legend: 'Time (Last Hour)',
                    legendOffset: 65,
                    legendPosition: 'middle',
                    tickValues: 4,
                    tickSize: 5,
                    tickPadding: 5
                  }}
                  axisLeft={{
                    legend: 'Status',
                    legendOffset: -50,
                    legendPosition: 'middle',
                    tickValues: [0, 1],
                    tickSize: 5,
                    tickPadding: 5,
                    format: v => v === 1 ? 'Detected' : 'Dry'
                  }}
                  colors={['#06b6d4']}
                  pointSize={6}
                  pointColor={{ theme: 'background' }}
                  pointBorderWidth={1.5}
                  pointBorderColor={{ from: 'serieColor' }}
                  useMesh={true}
                  enableGridX={false}
                  enableGridY={true}
                  enableArea={true}
                  areaOpacity={0.2}
                  curve="stepAfter"
                  lineWidth={3}
                  animate={true}
                  enablePoints={true}
                  tooltip={({ point }) => (
                    <div className="bg-white px-3 py-2 shadow-lg rounded-lg border border-gray-200">
                      <div className="text-xs font-medium text-gray-900">Time: {point.data.xFormatted}</div>
                      <div className="text-xs font-semibold text-cyan-600">Status: {Number(point.data.yFormatted) === 1 ? 'Water Detected' : 'Dry'}</div>
                    </div>
                  )}
                  theme={{
                    axis: {
                      ticks: {
                        text: { fontSize: 11, fill: '#6b7280' }
                      },
                      legend: {
                        text: { fontSize: 12, fontWeight: 600, fill: '#374151' }
                      }
                    },
                    grid: {
                      line: { stroke: '#e5e7eb', strokeWidth: 1 }
                    }
                  }}
                />
              ) : (
                <div className="flex items-center justify-center h-full text-gray-400">
                  Waiting for data...
                </div>
              )}
            </div>
          </div>
        </div>

        <div className="mt-4 sm:mt-6 md:mt-8 grid grid-cols-1 lg:grid-cols-2 gap-3 sm:gap-4 md:gap-6">
          {/* Water Level Chart */}
          <div className={`rounded-lg border border-gray-200 bg-white p-3 sm:p-4 md:p-6 transition-shadow duration-300 ${
            flashingCharts.has('distance') ? 'shadow-lg shadow-blue-500/50' : 'shadow-sm'
          }`}>
            <h3 className="text-sm sm:text-base md:text-lg font-semibold text-gray-900 mb-2 sm:mb-3 md:mb-4 flex items-center gap-2">
              <Waves className="h-4 w-4 sm:h-5 sm:w-5 text-blue-500" />
              Water Level History (1 Hour)
            </h3>
            <div style={{ height: '350px' }} className="sm:h-[400px]">
              {distanceHistory.length > 0 ? (
                <ResponsiveLine
                  data={[{ id: 'distance', data: sampledDistanceHistory }]}
                  margin={{ top: 20, right: 40, bottom: 85, left: 65 }}
                  xScale={{ type: 'point' }}
                  yScale={{ 
                    type: 'linear', 
                    min: 'auto', 
                    max: 'auto',
                    stacked: false,
                    nice: true
                  }}
                  axisBottom={{
                    tickRotation: -45,
                    legend: 'Time (Last Hour)',
                    legendOffset: 65,
                    legendPosition: 'middle',
                    tickValues: 4,
                    tickSize: 5,
                    tickPadding: 5
                  }}
                  axisLeft={{
                    legend: 'cm',
                    legendOffset: -50,
                    legendPosition: 'middle',
                    tickSize: 5,
                    tickPadding: 5,
                    format: v => v.toFixed(1)
                  }}
                  colors={['#3b82f6']}
                  pointSize={6}
                  pointColor={{ theme: 'background' }}
                  pointBorderWidth={1.5}
                  pointBorderColor={{ from: 'serieColor' }}
                  useMesh={true}
                  enableGridX={false}
                  enableGridY={true}
                  gridYValues={5}
                  animate={true}
                  curve="monotoneX"
                  enableArea={true}
                  areaOpacity={0.07}
                  lineWidth={3}
                  enablePoints={true}
                  tooltip={({ point }) => (
                    <div className="bg-white px-3 py-2 shadow-lg rounded-lg border border-gray-200">
                      <div className="text-xs font-medium text-gray-900">Time: {point.data.xFormatted}</div>
                      <div className="text-xs font-semibold text-blue-600">Distance: {Number(point.data.yFormatted).toFixed(1)} cm</div>
                    </div>
                  )}
                  theme={{
                    axis: {
                      ticks: {
                        text: { fontSize: 11, fill: '#6b7280' }
                      },
                      legend: {
                        text: { fontSize: 12, fontWeight: 600, fill: '#374151' }
                      }
                    },
                    grid: {
                      line: { stroke: '#e5e7eb', strokeWidth: 1 }
                    }
                  }}
                />
              ) : (
                <div className="flex items-center justify-center h-full text-gray-400">
                  Waiting for data...
                </div>
              )}
            </div>
          </div>

          {/* Flow Rate Chart */}
          <div className={`rounded-lg border border-gray-200 bg-white p-3 sm:p-4 md:p-6 transition-shadow duration-300 ${
            flashingCharts.has('flow') ? 'shadow-lg shadow-green-500/50' : 'shadow-sm'
          }`}>
            <h3 className="text-sm sm:text-base md:text-lg font-semibold text-gray-900 mb-2 sm:mb-3 md:mb-4 flex items-center gap-2">
              <Gauge className="h-4 w-4 sm:h-5 sm:w-5 text-green-500" />
              Flow Rate History (1 Hour)
            </h3>
            <div style={{ height: '350px' }} className="sm:h-[400px]">
              {flowRateHistory.length > 0 ? (
                <ResponsiveLine
                  data={[{ id: 'flowRate', data: sampledFlowRateHistory }]}
                  margin={{ top: 20, right: 40, bottom: 85, left: 65 }}
                  xScale={{ type: 'point' }}
                  yScale={{ 
                    type: 'linear', 
                    min: 'auto', 
                    max: 'auto',
                    stacked: false,
                    nice: true
                  }}
                  axisBottom={{
                    tickRotation: -45,
                    legend: 'Time (Last Hour)',
                    legendOffset: 65,
                    legendPosition: 'middle',
                    tickValues: 4,
                    tickSize: 5,
                    tickPadding: 5
                  }}
                  axisLeft={{
                    legend: 'L/min',
                    legendOffset: -50,
                    legendPosition: 'middle',
                    tickSize: 5,
                    tickPadding: 5,
                    format: v => v.toFixed(1)
                  }}
                  colors={['#22c55e']}
                  pointSize={6}
                  pointColor={{ theme: 'background' }}
                  pointBorderWidth={1.5}
                  pointBorderColor={{ from: 'serieColor' }}
                  useMesh={true}
                  enableGridX={false}
                  enableGridY={true}
                  gridYValues={5}
                  animate={true}
                  curve="monotoneX"
                  enableArea={true}
                  areaOpacity={0.07}
                  lineWidth={3}
                  enablePoints={true}
                  tooltip={({ point }) => (
                    <div className="bg-white px-3 py-2 shadow-lg rounded-lg border border-gray-200">
                      <div className="text-xs font-medium text-gray-900">Time: {point.data.xFormatted}</div>
                      <div className="text-xs font-semibold text-green-600">Flow Rate: {Number(point.data.yFormatted).toFixed(2)} L/min</div>
                    </div>
                  )}
                  theme={{
                    axis: {
                      ticks: {
                        text: { fontSize: 11, fill: '#6b7280' }
                      },
                      legend: {
                        text: { fontSize: 12, fontWeight: 600, fill: '#374151' }
                      }
                    },
                    grid: {
                      line: { stroke: '#e5e7eb', strokeWidth: 1 }
                    }
                  }}
                />
              ) : (
                <div className="flex items-center justify-center h-full text-gray-400">
                  Waiting for data...
                </div>
              )}
            </div>
          </div>
        </div>

        {sensorData && (
          <div className="mt-4 sm:mt-6 text-xs sm:text-sm text-gray-600 text-center">
            Last updated: {new Date().toLocaleString()}
          </div>
        )}
      </div>
    </div>
  );
}
