require("dotenv").config();
const express = require("express");
const app = express();
const cors = require("cors");
const { MongoClient, ServerApiVersion, ObjectId } = require("mongodb");

app.use(cors());
app.use(express.json());
const port = process.env.PORT || 5000;
const uri = `mongodb+srv://${process.env.DB_USER}:${process.env.DB_PASSWORD}@cluster0.3meil.mongodb.net/?retryWrites=true&w=majority&appName=Cluster0`;

const client = new MongoClient(uri, {
  serverApi: {
    version: ServerApiVersion.v1,
    strict: true,
    deprecationErrors: true,
  },
});

app.get("/", (req, res) => {
  res.send("Smart Dustbin server is running");
});
async function run() {
  try {
    // await client.connect();
    // await client.db("admin").command({ ping: 1 });
    console.log(
      "Pinged your deployment. You successfully connected to MongoDB!"
    );
    const database = client.db("SmartDustbin");
    const collection = database.collection("readings");

    let latestData;
    app.post("/api/store", async (req, res) => {
      try {
        const { binLevel, autoOpen, manualOpen } = req.body;

        if (autoOpen || manualOpen) {
          return res.json({ message: "Data not stored as autoOpen or manualOpen is true" });
        }

        const options = {
          sort: { timestamp: -1 },
          limit: 1,
        };

        const cursor = collection.find({}, options);
        const data = await cursor.toArray();
        latestData = data[0];

        if (latestData?.binLevel !== binLevel) {
          await collection.insertOne({
            binLevel: binLevel,
            timestamp: new Date(),
          });
        }

        res.json({ message: "Data stored successfully" });
      } catch (err) {
        console.error("Error inserting data:", err);
        res.status(500).json({ message: "Error storing data" });
      }
    });

    // get all data
    app.get("/api/readings", async (req, res) => {
      try {
        const cursor = collection.find({});
        const data = await cursor.toArray();
        res.json(data);
      } catch (err) {
        console.error("Error fetching data:", err);
        res.status(500).json({ message: "Error fetching data" });
      }
    });
  } finally {
    //   await client.close();
  }
}
run().catch(console.dir);

app.listen(port, () => {
  console.log(`Server running on port ${port}`);
});
