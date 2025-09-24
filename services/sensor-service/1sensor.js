
const express = require("express");
const mysql = require("mysql2");

const app = express();
app.use(express.json());

const db = mysql.createConnection({
  host: "localhost",
  user: db_user,
  password: db_password,
  database: db_name
});


db.connect(err => {
  if (err) {
    console.error(" MySQL connection error:", err.message);
    process.exit(1);
  } else {
    console.log(" Connected to MySQL (1-sensor)");
  }
});


app.post("/data", (req, res) => {
  try {
    const { device_id, temperature, humidity, timestamp } = req.body;

    if (!device_id || !temperature || !humidity || !timestamp) {
      return res.status(400).json({ error: "Missing fields" });
    }

    const sql = `
      INSERT INTO sensor_readings (device_id, temperature, humidity, timestamp)
      VALUES (?, ?, ?, ?)
    `;
    db.query(sql, [device_id, temperature, humidity, timestamp], (err) => {
      if (err) {
        console.error(" Error inserting into DB:", err.message);
        return res.status(500).json({ error: "DB error" });
      }
      console.log("Inserted into DB:", req.body);
      res.json({ message: "Data stored in MySQL" });
    });
  } catch (err) {
    console.error("Unexpected error:", err.message);
    res.status(500).json({ error: "Failed to store data" });
  }
});


app.get("/health", (req, res) => {
  res.json({ status: "ok" });
});


const PORT = sensor1_port;
app.listen(PORT, () => {
  console.log(`1st Sensor Service running on port ${PORT}`);
});

