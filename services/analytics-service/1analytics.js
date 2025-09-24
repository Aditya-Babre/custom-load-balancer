// analytics-service.js
const express = require("express");
const fs = require("fs");
const path = require("path");

const app = express();
app.use(express.json());

const logFile = path.join(__dirname, "../../logs/logs.txt");

if (!fs.existsSync(path.dirname(logFile))) {
  fs.mkdirSync(path.dirname(logFile), { recursive: true });
}

app.post("/data", (req, res) => {
  try {
    const { device_id, temperature, humidity, timestamp } = req.body;

    if (!device_id || !temperature || !humidity || !timestamp) {
      return res.status(400).json({ error: "Missing fields" });
    }

    const logEntry = `${timestamp} | ${device_id} | Temp: ${temperature}°C | Humidity: ${humidity}%\n`;

    fs.appendFileSync(logFile, logEntry);
    console.log("Logged to file:", logEntry.trim());

    res.json({ message: "Data logged to file" });
  } catch (err) {
    console.error("Error logging data:", err.message);
    res.status(500).json({ error: "Failed to log data" });
  }
});


app.get("/average", (req, res) => {
  if (!fs.existsSync(logFile)) return res.json({ average: null });

  const lines = fs.readFileSync(logFile, "utf-8").trim().split("\n");
  let totalTemp = 0, totalHum = 0, count = 0;

  for (const line of lines) {
    const match = line.match(/Temp: ([\d.]+)°C \| Humidity: ([\d.]+)%/);
    if (match) {
      totalTemp += parseFloat(match[1]);
      totalHum += parseFloat(match[2]);
      count++;
    }
  }

  if (count === 0) return res.json({ average: null });

  res.json({
    avgTemperature: (totalTemp / count).toFixed(2),
    avgHumidity: (totalHum / count).toFixed(2),
    samples: count
  });
});


app.get("/health", (req, res) => {
  res.json({ status: "ok" });
});


const PORT = analytics1_port;
app.listen(PORT, () => {
  console.log(`1st Analytics Service running on port ${PORT}`);
});


