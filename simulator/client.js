const axios = require("axios");

function getMySQLTimestamp() {
  const now = new Date();
  const addTime = 5.5 * 60 * 60 * 1000; 
  const istTime = new Date(now.getTime() + addTime);
  return istTime.toISOString().slice(0, 19).replace("T", " ");
}

function sendSensorData() {
  const data = {
    device_id: "sensor_client",
    temperature: (20 + Math.random() * 10).toFixed(2),
    humidity: (30 + Math.random() * 20).toFixed(2),
    timestamp: getMySQLTimestamp()
  };

  axios.post("http://localhost:8080/sensor", data)
    .then(res => console.log("Sent SENSOR data via LB ->", res.data))
    .catch(err => console.error("Error sending SENSOR data via LB:", err.message));
}

function sendAnalyticsData() {
  const data = {
    device_id: "analytics_client",
    temperature: (20 + Math.random() * 10).toFixed(2),
    humidity: (30 + Math.random() * 20).toFixed(2),
    timestamp: getMySQLTimestamp()
  };

  axios.post("http://localhost:8080/analytics", data)
    .then(res => console.log("Sent ANALYTICS data via LB ->", res.data))
    .catch(err => console.error("Error sending ANALYTICS data via LB:", err.message));
}

setInterval(sendSensorData, 3000);

setInterval(sendAnalyticsData, 3000);
