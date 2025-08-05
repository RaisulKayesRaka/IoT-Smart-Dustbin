import { useEffect, useState } from "react";
import axios from "axios";

export default function App() {
  const [readings, setReadings] = useState([]);

  useEffect(() => {
    fetchData(); // Initial load
    const interval = setInterval(fetchData, 5000); // Poll every 5s
    return () => clearInterval(interval); // Cleanup on unmount
  }, []);

  const fetchData = async () => {
    try {
      const res = await axios.get(
        "https://smart-dustbin-two.vercel.app/api/readings",
      );
      const sorted = res.data.sort(
        (a, b) => new Date(b.timestamp) - new Date(a.timestamp),
      );
      setReadings(sorted);
    } catch (err) {
      console.error("Error fetching data:", err);
    }
  };

  return (
    <div className="min-h-screen bg-gray-100 p-4">
      <div className="mx-auto max-w-4xl rounded-2xl bg-white p-6 shadow">
        <h1 className="mb-4 text-center text-2xl font-bold">
          Smart Dustbin Readings
        </h1>
        <div className="overflow-x-auto">
          <table className="w-full table-auto border-collapse">
            <thead>
              <tr className="bg-gray-200 text-left">
                <th className="p-3">#</th>
                <th className="p-3">Bin Level (%)</th>
                <th className="p-3">Timestamp</th>
              </tr>
            </thead>
            <tbody>
              {readings.map((reading, index) => (
                <tr key={reading._id} className="border-b hover:bg-gray-50">
                  <td className="p-3">{index + 1}</td>
                  <td className="p-3">{reading.binLevel}</td>
                  <td className="p-3">
                    {new Date(reading.timestamp).toLocaleString()}
                  </td>
                </tr>
              ))}
              {readings.length === 0 && (
                <tr>
                  <td colSpan="3" className="p-4 text-center text-gray-500">
                    No data found.
                  </td>
                </tr>
              )}
            </tbody>
          </table>
        </div>
      </div>
    </div>
  );
}
