# BLACKBOY Studio OS — Build Instructions

## Prerequisites

| Tool | Version | Notes |
|------|---------|-------|
| CMake | ≥ 3.20 | |
| Qt 6 | ≥ 6.5 | Modules: Widgets, Network, WebSockets, Sql, Charts, Multimedia, Svg |
| C++ Compiler | C++17 | MSVC 2022 / GCC 11+ / Clang 14+ |
| MongoDB C++ Driver | ≥ 3.7 | Optional — SQLite fallback if absent |
| Android NDK | r25+ | Android target only |
| Xcode | ≥ 14 | macOS / iOS target only |

---

## 1. Clone & configure

```bash
git clone https://github.com/blackboy/bb-studio-os.git
cd bb-studio-os
mkdir build && cd build
```

---

## 2. Desktop Build

### Windows (.exe → .msi)
```bat
cmake .. -G "Visual Studio 17 2022" -A x64 ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DQt6_DIR=C:/Qt/6.5.3/msvc2022_64/lib/cmake/Qt6
cmake --build . --config Release
cpack -G WIX          # → BBStudioOS-1.0.0-win64.msi
cpack -G ZIP          # → BBStudioOS-1.0.0-win64.zip
```

### macOS (.app → .dmg)
```bash
cmake .. -DCMAKE_BUILD_TYPE=Release \
    -DQt6_DIR=$(brew --prefix qt@6)/lib/cmake/Qt6
cmake --build . --parallel
cpack -G DragNDrop    # → BBStudioOS-1.0.0-macOS.dmg
# macdeployqt runs automatically as POST_BUILD
```

### Linux (.AppImage / .deb)
```bash
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel $(nproc)
cpack -G DEB          # → bbstudioos_1.0.0_amd64.deb
# For AppImage (requires linuxdeployqt):
cd bin && bash ../deploy/build_appimage.sh
```

---

## 3. Android (.apk)

```bash
cmake .. \
    -DCMAKE_SYSTEM_NAME=Android \
    -DCMAKE_ANDROID_NDK=$ANDROID_NDK_HOME \
    -DCMAKE_ANDROID_API=26 \
    -DANDROID_ABI=arm64-v8a \
    -DQt6_DIR=$QT6_ANDROID_DIR/lib/cmake/Qt6 \
    -DCMAKE_BUILD_TYPE=Release

cmake --build . --parallel
# Qt generates APK automatically via androiddeployqt
# Output: bin/android-build/build/outputs/apk/release/BBStudioOS-release.apk
```

---

## 4. iOS (.ipa)

```bash
cmake .. \
    -G Xcode \
    -DCMAKE_SYSTEM_NAME=iOS \
    -DCMAKE_OSX_SYSROOT=iphoneos \
    -DQt6_DIR=$QT6_IOS_DIR/lib/cmake/Qt6

cmake --build . --config Release -- CODE_SIGN_IDENTITY="Apple Development"
# Open BBStudioOS.xcodeproj in Xcode → Archive → Distribute
```

---

## 5. Running the stack

### Backend server
```bash
./BBStudioServer --port 8080 --ws 8081 --db mongodb://localhost:27017
```

### Frontend app (offline / SQLite)
```bash
./BBStudioOS --offline
```

### Frontend app (MongoDB)
```bash
./BBStudioOS --db mongodb://localhost:27017
```

---

## 6. API Reference (HTTP)

| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | /health | Server health + DB status |
| GET | /api/shots?project_id=X | Get all shots for project |
| POST | /api/shots | Create shot |
| PUT | /api/shots/:id | Update shot |
| DELETE | /api/shots/:id | Delete shot |
| PATCH | /api/shots/:id/bids | Update artist bids |
| POST | /api/shots/:id/bids/auto-distribute | Equal split |
| POST | /api/shots/:id/bids/scale | Scale proportionally |
| POST | /api/shots/:id/bids/validate | Validate bid constraints |
| GET | /api/projects/:id/heatmap | Heatmap data |
| GET | /api/projects | List projects |
| GET | /api/artists | List artists |

---

## 7. WebSocket Events

Connect to `ws://localhost:8081/ws`

| Event | Direction | Payload |
|-------|-----------|---------|
| `shot_created` | Server→Client | Shot JSON |
| `shot_updated` | Server→Client | Shot JSON |
| `bid_updated` | Server→Client | Shot summary |
| `over_allocation` | Server→Client | `{shot_code, over_amount}` |
| `notification` | Server→Client | `{message}` |
| `subscribe` | Client→Server | `{channel: "project:id"}` |
| `heartbeat` | Client→Server | `{timestamp}` |

---

## 8. Bid Engine API (C++)

```cpp
// RULE 1: Validate
ValidationResult vr = BidEngine::validateBids(shotBid, artistBids);

// FEATURE 1: Auto distribute equally
QVector<double> vals = BidEngine::autoDistribute(shotBid, artistCount);

// FEATURE 2: Scale proportionally
QVector<double> scaled = BidEngine::scaleBids(oldBids, newShotBid);

// FEATURE 3: Over-allocation check
bool over = BidEngine::isOverAllocated(shotBid, artistBids);
double excess = BidEngine::overAllocationAmount(shotBid, artistBids);

// FEATURE 4: Heatmap
double score = BidEngine::calculateHeatScore(shotBid, avgBid);
int level    = BidEngine::heatLevel(score);  // 0=green,1=yellow,2=red
```

---

## 9. Project Structure

```
bb-studio-os/
├── CMakeLists.txt              ← Root build
├── src/
│   ├── shared/                 ← bb_shared static lib (models, DB, network, utils)
│   │   ├── models/             ← Shot, Project, Sequence, Artist, BidEngine, HeatmapEngine
│   │   ├── database/           ← DbManager (MongoDB + SQLite fallback), SqliteCache
│   │   ├── network/            ← WebSocketClient, ApiClient
│   │   └── utils/              ← Logger, Config, LicenseManager, CryptoUtils
│   ├── frontend/               ← BBStudioOS Qt Widgets desktop+mobile app
│   │   ├── main.cpp
│   │   ├── mainwindow.h/cpp
│   │   ├── widgets/            ← ShotTableWidget, BidPanelWidget, HeatmapWidget…
│   │   ├── dialogs/            ← AddShotDialog, SettingsDialog, LicenseDialog…
│   │   ├── models/             ← ShotTableModel, ArtistTableModel (Qt item models)
│   │   ├── controllers/        ← ShotController, BidController
│   │   ├── style/              ← ThemeManager (dark_theme.qss glassmorphism)
│   │   └── resources/          ← icons, fonts, QSS stylesheet
│   └── backend/                ← BBStudioServer C++ REST + WebSocket server
│       ├── main_server.cpp
│       ├── server/             ← HttpServer, WebSocketServer
│       ├── handlers/           ← Shot/Bid/Auth/Project/Notification handlers
│       ├── middleware/          ← Auth, CORS
│       └── services/           ← Bid, Notification, Email, License, Update
├── android/                    ← AndroidManifest.xml, build.gradle, styles
├── ios/                        ← Info.plist
├── deploy/                     ← install_rules.cmake, .desktop, AppImage script
└── docs/                       ← BUILD.md, LICENSE.txt
```
