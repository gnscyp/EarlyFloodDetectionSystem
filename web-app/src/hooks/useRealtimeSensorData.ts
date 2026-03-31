import { useEffect, useState } from 'react'

export interface SensorData {
  timestamp: string
  temperature: number
  distance: number | null
  waterDetected: boolean
  flowRate: number
}

export interface DataPoint {
  x: string
  y: number
}

export interface ChartData {
  id: string
  data: DataPoint[]
}

export function useRealtimeSensorData() {
  const [sensorData, setSensorData] = useState<SensorData | null>(null)
  const [isConnected, setIsConnected] = useState(false)
  const [error, setError] = useState<string | null>(null)
  const [isLoading, setIsLoading] = useState(true)
  
  // Historical data for charts (last 20 data points)
  const [temperatureHistory, setTemperatureHistory] = useState<DataPoint[]>([])
  const [distanceHistory, setDistanceHistory] = useState<DataPoint[]>([])
  const [flowRateHistory, setFlowRateHistory] = useState<DataPoint[]>([])
  const [waterDetectionHistory, setWaterDetectionHistory] = useState<DataPoint[]>([])
  
  const MAX_HISTORY_LENGTH = 20

  // Load historical data on mount
  useEffect(() => {
    const loadHistoricalData = async () => {
      try {
        const apiUrl = import.meta.env.VITE_WS_URL?.replace('wss://', 'https://').replace('ws://', 'http://').replace('/ws', '')
        
        // Fetch latest sensor data
        const latestResponse = await fetch(`${apiUrl}/api/latest`)
        if (latestResponse.ok) {
          const latestData = await latestResponse.json()
          setSensorData(latestData)
        }

        // Fetch historical data for charts
        const historyResponse = await fetch(`${apiUrl}/api/history`)
        if (historyResponse.ok) {
          const historyData = await historyResponse.json()
          
          // Reverse to show oldest to newest
          const sortedData = historyData.reverse()
          
          // Populate chart histories
          const tempData: DataPoint[] = []
          const distData: DataPoint[] = []
          const flowData: DataPoint[] = []
          const waterData: DataPoint[] = []
          
          sortedData.forEach((record: any) => {
            const timestamp = new Date(record.timestamp).toLocaleTimeString()
            tempData.push({ x: timestamp, y: record.temperature })
            if (record.distance !== null) {
              distData.push({ x: timestamp, y: record.distance })
            }
            flowData.push({ x: timestamp, y: record.flowRate })
            waterData.push({ x: timestamp, y: record.waterDetected ? 1 : 0 })
          })
          
          setTemperatureHistory(tempData)
          setDistanceHistory(distData)
          setFlowRateHistory(flowData)
          setWaterDetectionHistory(waterData)
        }
      } catch (err) {
        console.error('Failed to load historical data:', err)
      } finally {
        setIsLoading(false)
      }
    }

    loadHistoricalData()
  }, [])

  useEffect(() => {
    const wsUrl = import.meta.env.VITE_WS_URL || 'ws://localhost:8787/ws'
    let ws: WebSocket
    let reconnectTimeout: number

    const connect = () => {
      try {
        ws = new WebSocket(wsUrl)

        ws.onopen = () => {
          console.log('WebSocket connected to Cloudflare Worker')
          setIsConnected(true)
          setError(null)
        }

        ws.onmessage = (event) => {
          try {
            const data = JSON.parse(event.data)
            console.log('Received sensor data:', data)
            setSensorData(data)
            
            // Update historical data for charts
            const timestamp = new Date().toLocaleTimeString()
            
            // Update temperature history
            setTemperatureHistory(prev => {
              const newData = [...prev, { x: timestamp, y: data.temperature }]
              return newData.slice(-MAX_HISTORY_LENGTH)
            })
            
            // Update distance history (only if not null)
            if (data.distance !== null) {
              setDistanceHistory(prev => {
                const newData = [...prev, { x: timestamp, y: data.distance }]
                return newData.slice(-MAX_HISTORY_LENGTH)
              })
            }
            
            // Update flow rate history
            setFlowRateHistory(prev => {
              const newData = [...prev, { x: timestamp, y: data.flowRate }]
              return newData.slice(-MAX_HISTORY_LENGTH)
            })
            
            // Update water detection history (1 = detected, 0 = dry)
            setWaterDetectionHistory(prev => {
              const newData = [...prev, { x: timestamp, y: data.waterDetected ? 1 : 0 }]
              return newData.slice(-MAX_HISTORY_LENGTH)
            })
          } catch (err) {
            console.error('Failed to parse message:', err)
          }
        }

        ws.onerror = (err) => {
          console.error('WebSocket error:', err)
          setError('WebSocket connection error')
        }

        ws.onclose = () => {
          console.log('WebSocket disconnected, reconnecting in 3s...')
          setIsConnected(false)
          reconnectTimeout = setTimeout(connect, 3000)
        }
      } catch (err) {
        console.error('Error connecting to WebSocket:', err)
        setError(err instanceof Error ? err.message : 'Unknown error occurred')
      }
    }

    connect()

    return () => {
      clearTimeout(reconnectTimeout)
      if (ws) {
        ws.close()
      }
    }
  }, [])

  return { 
    sensorData, 
    isConnected, 
    error,
    isLoading,
    temperatureHistory,
    distanceHistory,
    flowRateHistory,
    waterDetectionHistory
  }
}
