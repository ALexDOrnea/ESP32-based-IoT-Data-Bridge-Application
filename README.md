# ESP32 BLE + WiFi Data Bridge

This project implements an ESP32-based bridge that communicates with a mobile application over **Bluetooth Low Energy (BLE)** and retrieves data from a remote **HTTP API** over WiFi. The device exposes a BLE service and characteristic that allow the mobile application to send JSON commands and receive JSON-formatted responses.

## Features
- Broadcasts a BLE service used for communication with a mobile app
- Scans local WiFi networks and reports results over BLE
- Connects to a specified WiFi network on request
- Fetches data from a remote API endpoint and streams items to the mobile app
- Retrieves detailed information about a selected item
- Encodes all data in JSON format and sends it using BLE notifications

## BLE Service
- **Service UUID:** `91bad492-b950-4226-aa2b-4ede9fa42f59`
- **Characteristic UUID:** `ca73b3ba-39f6-4ab3-91ae-186dc9577d99`

### Communication Model
The mobile application writes JSON commands to the characteristic. 
The ESP32 responds by sending JSON objects through BLE notifications.

### Example Command
```json
{
  "action": "getNetworks",
  "teamId": "A43"
}
```

## WiFi Interaction
### Scan WiFi networks
- Action: `getNetworks`
- Responds with SSID, signal strength, encryption type, and team ID

### Connect to WiFi
- Action: `connect`
- Parameters: `ssid`, `password`
- Reports whether the connection succeeded

## HTTP API Integration
The device fetches card data from:
- `http://proiectia.bogdanflorea.ro/api/hearthstone/cards`
- `http://proiectia.bogdanflorea.ro/api/hearthstone/card?cardId=...`

### Actions
- **getData** — Retrieves a full list of cards, streaming each entry as a JSON document
- **getDetails** — Retrieves and formats detailed information for a specific card

## JSON Response Format
Each BLE notification contains a JSON object. Examples include:

### WiFi Network Response
```json
{
  "ssid": "NetworkName",
  "strength": -55,
  "encryption": 3,
  "teamId": "A43"
}
```

### Card Data Response
```json
{
  "id": "CARD_001",
  "name": "Example Name",
  "image": "https://example/image.jpg",
  "teamId": "A43"
}
```

### Card Details Response
```json
{
  "action": "getDetails",
  "cardId": "CARD_001",
  "id": "CARD_001",
  "name": "Example Name",
  "image": "https://example/image.jpg",
  "description": "Formatted description text...",
  "teamId": "A43"
}
```

## Code Structure
- **BLE setup:** Initializes server, service, characteristic, and advertising
- **Callbacks:** Handle BLE events and incoming writes
- **WiFi handling:** Scanning and connection logic
- **HTTP requests:** Fetching card lists and details
- **JSON utilities:** Parsing, building, and sending BLE messages

## Setup & Usage
1. Flash the firmware onto an ESP32.
2. Open the serial monitor at **115200 baud**.
3. Pair the mobile application with the BLE device named **"HeartstoneBLE"**.
4. Send JSON commands from the app to interact with WiFi and API features.

## Notes
- The project uses `DynamicJsonDocument` extensively; memory must be carefully managed.
- BLE messages are rate-limited with a short delay to ensure stability.
- If the device disconnects from BLE, WiFi state is cleared.

## License
This project is provided for educational and demonstrative purposes.

