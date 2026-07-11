# 🏫 Smart Classroom IoT — Energy Monitoring System
> Powered by ESP32, MongoDB Atlas, Node.js/Express, and Styled with Mode Analytics design principles.

An advanced real-time energy analytics and automation system designed for smart classrooms. It detects room presence using a PIR sensor, auto-toggles appliances when occupied or vacant, and syncs aggregated metrics to a MongoDB Atlas cloud database when internet access is available, while hosting a local captive portal for manual classroom configuration.

---

## 📸 Screenshots & UI Style
The dashboard frontend and local captive portal are designed to match the **Mode Analytics** premium branding:
*   **Canvas theme**: Sleek deep-forest green background (`#033f2d`) with accent highlights in chartreuse-lime (`#c8f06a`).
*   **Card contrast**: Soft cream (`#edf2e3`) and lime-green floating panels with a rounded design system.
*   **Typography**: Warm editorial serifs (`Fraunces`) for metrics and display headers combined with clean geometric sans-serifs (`Inter`) for data logs and widgets.

### Energy Monitoring Dashboard
![Energy Monitoring Dashboard](energy_monitoring_dashboard.png)

### Smart Classroom IoT Dashboard
![Smart Classroom IoT Dashboard](Smart_Classroom_IoT_Dashboard.png)

---

## 📂 Project Structure

*   **`fullandfinal.ino`**: ESP32 C++ firmware containing sensor loops, captive portal routes, and embedded HTML/CSS constants.
*   **`esp/index.html`**: Web-based frontend client for remote analytics fetching from the MongoDB cloud API.
*   **`esp/server.js`**: Node.js/Express backend that receives synced metrics from the ESP32 and serves the web frontend.
*   **`preview_ino.js`**: Local utility script to extract and preview the embedded `.ino` portal design in any browser without needing to flash the ESP32.

---

## ⚡ Hardware Specifications & Circuit Diagram

### Required Components
1.  **ESP32 Development Board** (NodeMCU-32S / ESP32 DevKitC)
2.  **HC-SR501 PIR Motion Sensor** (Presence detection)
3.  **2-Channel Relay Module** (Active LOW relays for switching appliances)
4.  **Connecting Wires & Breadboard**
5.  **Appliance Loads** (Defaults: 40W Light, 75W Fan)

### 🔌 Pin Out / Wiring Connections

| Component | Pin Name | ESP32 GPIO Pin | Description / Notes |
| :--- | :--- | :--- | :--- |
| **HC-SR501 PIR** | OUT | **GPIO 14** | High = Motion detected |
| **Relay 1** | IN1 (Light) | **GPIO 26** | Control pin for Light (Active LOW) |
| **Relay 2** | IN2 (Fan) | **GPIO 25** | Control pin for Fan (Active LOW) |
| **Power Supply**| VCC / GND | **5V / GND** | Standard power rails |

### 🗺️ Schematic / Connections Diagram
Below is the connections diagram mapping the components to the ESP32 development board:

![Connection Diagram](Untitled%20Sketch%202_bb.png)

---

## 🛠️ Software Setup & Installation

### Step 1: Set Up Arduino IDE (For ESP32 Firmware)
1.  Download and install the latest **Arduino IDE** (2.x recommended).
2.  Open **File > Preferences**.
3.  In the **Additional Boards Manager URLs** field, paste the Espressif Board URL:
    `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
4.  Open **Tools > Board > Boards Manager**, search for `esp32`, and install the `esp32` package by **Espressif Systems**.
5.  Set your target board configuration:
    *   **Board**: Select `ESP32 Dev Module` (or your specific ESP32 board).
    *   **Upload Speed**: `921600` (or `115200` if upload fails).
    *   **Port**: Select the COM port associated with your connected ESP32.

### Step 2: Configure credentials in `.ino`
Open `fullandfinal.ino` in Arduino IDE and set your local WiFi network configuration to enable automated MongoDB syncing:
```cpp
// Access Point credentials (hosted by ESP32)
const char* ap_ssid = "SmartClass_AP";
const char* ap_password = "12345678";

// Station credentials (your home/office WiFi hotspot for internet syncing)
const char* sta_ssid = "Your_WiFi_Name";
const char* sta_password = "Your_WiFi_Password";
```
Click **Upload** in Arduino IDE to compile and write the code to your ESP32 board.

### Step 3: Set Up Local Web Server & DB Sync
If you are deploying or hosting the backend/analytics dashboard locally:
1.  Install **Node.js** (v16+).
2.  Navigate to the `esp` directory:
    ```bash
    cd esp
    ```
3.  Install Express, Mongoose, and CORS dependencies:
    ```bash
    npm install
    ```
4.  Run the local Node.js application server:
    ```bash
    npm start
    ```
5.  Open your browser and navigate to `http://localhost:5000` to view the synced dashboard.

---

## 🧪 Local Testing Without ESP32 (UI Verification)

To quickly edit, compile, and preview the captive portal layout contained within the C++ file `fullandfinal.ino` directly in your PC's browser:
1.  Run the local parser script from your project root:
    ```bash
    node preview_ino.js
    ```
2.  This creates `ino_preview.html` by combining the inline C++ strings.
3.  Double-click `ino_preview.html` or open it with your web browser to visually inspect the exact dashboard layouts, responsive grids, and font faces.

---

## 🤖 System Logic & Operation

1.  **AP Portal Mode**: The ESP32 starts its own hotspot `SmartClass_AP` (IP: `192.168.4.1`). Anyone connecting to it can view the real-time panel, toggle manual mode, and add or remove appliances dynamically.
2.  **Occupancy Automations (Auto Mode)**:
    *   If the **PIR sensor** detects motion, the room state changes to **Occupied**.
    *   If no motion is detected for the duration of `vacantDelay` (configurable, default `30s`), the room status marks itself as **Vacant**.
    *   In Auto Mode, appliances are turned ON when occupied, and switched to Standby (OFF) when vacant.
3.  **Background Cloud Syncing**:
    *   Every 30 seconds, the ESP32 temporarily switches its radio client to join the target WiFi network, POSTs the latest power consumption logs to MongoDB, and returns to serving the local AP network.

---

## 🌐 Deploying the Express Server to Render

To deploy your backend dashboard service to **Render.com** (so it runs 24/7 on the cloud):

### 1. Push Your Code to GitHub
Ensure your project repository contains the root structure with the `esp/` directory (housing `server.js` and `package.json`).

### 2. Configure Render Web Service
1.  Log in to [Render](https://render.com/) and click **New + > Web Service**.
2.  Connect your GitHub repository.
3.  Fill in the Web Service settings as follows:
    *   **Name**: `esp-energy-dashboard` (or any custom name)
    *   **Region**: Select the region closest to you
    *   **Language**: `Node`
    *   **Root Directory**: `esp` *(Critical: This tells Render to compile inside the `esp` subdirectory)*
    *   **Build Command**: `npm install`
    *   **Start Command**: `npm start`
    *   **Instance Type**: `Free`
4.  Under the **Environment** tab in Render, click **Add Environment Variable**:
    *   **Key**: `MONGODB_URI`
    *   **Value**: `mongodb+srv://Vighnesh:Blade%402004@cluster0.uqi1sas.mongodb.net/?appName=Cluster0`
5.  Click **Deploy Web Service**.

### 3. Update ESP32 API Endpoint
Your live backend URL is:**[https://esp-2-om6t.onrender.com](https://esp-2-om6t.onrender.com)**

Ensure the endpoint is set in both files:
*   In `fullandfinal.ino` (line 22):
    ```cpp
    const char* apiEndpoint = "https://esp-2-om6t.onrender.com/api/energy";
    ```
*   In `esp/index.html` (line 555):
    ```js
    const API_URL = "https://esp-2-om6t.onrender.com/api/energy";
    ```
Flash the updated code to your ESP32 so it uploads logs directly to your live Render service.
