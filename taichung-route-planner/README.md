# 台中行程最佳化 | Taichung Route Optimization Lab

以 Streamlit 作為前端、原始 C++ DFS + Branch & Bound 作為求解器的專題網站。含 Greedy 初始解比較、每日時間軸、真實台中地圖（概略標記）、效能統計、CSV 與 JSON 匯出。

## 1. GitHub + Streamlit Community Cloud 部署

1. 解壓縮 ZIP。在 GitHub 建立新 repository，例如 `taichung-route-planner`。
2. 將此專案根目錄的所有檔案與 `.streamlit` 資料夾上傳至 repository 根目錄，不要只上傳 ZIP。若使用網頁上傳，隱藏資料夾可能不會顯示，可手動建立 `.streamlit/config.toml`（僅主題樣式，可選）。
3. 到 https://share.streamlit.io/ 登入並連結 GitHub，選擇建立 app 並部署現有 repository。
4. Repository 選你剛建立的 repo，Branch 選 `main`（或實際分支），Main file path 填 `app.py`。Advanced settings 若需要可選 Python 3.11 或 3.12。
5. 按 Deploy。`requirements.txt` 會安裝 Python 套件，`packages.txt` 會在 Linux 安裝 `g++`；首次載入時 Python 編譯 C++（不需要上傳 .exe）。之後點「開始最佳化」。

官方文件：https://docs.streamlit.io/deploy/streamlit-community-cloud/deploy-your-app/deploy

## 2. 本機執行（Windows、Linux）

需 Python 3.10+ 和支援 C++17 的 g++（Windows 可用 MinGW-w64，確認 `g++ --version` 正常）。macOS 原始碼使用 GNU `bits/stdc++.h`，請使用 GNU GCC 而非 Apple Clang，並使 GNU g++ 可從 PATH 呼叫。

```bash
python -m pip install -r requirements.txt
python -m streamlit run app.py
```

瀏覽器會開啟 Streamlit 顯示的 Local URL，通常為 http://localhost:8501。

## 3. 專案結構

- `app.py`：Streamlit UI、Plotly 圖表、表格、匯出。
- `locations.py`：景點經緯度對照、常用地標、最近點比對。
- `map_view.py`：OpenStreetMap 地圖標記。
- `test_locations.py`：位置比對及地圖資料測試。
- `backend.py`：編譯 C++ 並使用 subprocess 傳入數值參數、讀回 JSON；無 shell 字串拼接。
- `solver_cli.cpp`：C++ JSON 介面，直接 include 原始求解器，保留原本 console main。
- `dfs_branch_and_bound_fixed.cpp`：原本修正過的 DFS + B&B 求解器，未改搜尋邏輯。
- `requirements.txt`、`packages.txt`：Python / Linux 依賴。
- `.streamlit/config.toml`：UI 主題設定。
- `test_backend.py`：不依賴 Streamlit 的 C++ 整合測試。

編譯時只編譯 `solver_cli.cpp`（已 include 原始 cpp），不要把兩個 cpp 同時編譯連結。後端在同一 Streamlit worker 內快取編譯結果，並依序執行求解請求。

## 4. 使用方式與模型說明

預設：2 天、全部 28 景點、起點 (9,11)、無成本上限。每日上午 09:00 至晚上 21:30，距離權重 3，移動時間 4 分鐘/km。可改為自訂 1–7 天、起點 X/Y 0–30、成本上限 0–100000；選擇「10 景點實驗組」則預設 4 天。這是網頁端輸入範圍，並未修改 C++ solver 的最佳化邏輯。

目標先最大化造訪數，平手才最小化 `cost = crowd + 3 * distance`。成本是分數而非台幣，人潮是資料庫固定分數；網格座標非 GPS，路線不含回到出發點。真實地圖僅供位置展示，不重新計算行車路線或成本。景點資料、營業時間、距離皆來自 C++ 模型，不可視為實際旅遊資訊。部分名稱保留英文以避免誤譯。

DFS 搜尋時間約 5 秒；達到上限會顯示 TIME LIMIT，最佳可行解不是已證明的全域最優。COMPLETE 表示搜尋完成（依模型、目標及浮點容差）。同一輸入在不同電腦可能因搜尋時間限制得到不同答案。Greedy 比較使用原本 solver 的 `seedWithGreedy()`，不是另外重寫 Python 演算法；DFS 計時包含初始化和 Greedy seed，Greedy 計時只有 seed 函式。正式測速宜同機、同編譯設定、多次重複。

## 5. 自我測試

```bash
python test_backend.py
```

預設 Greedy 為 7/28，總成本 323.1；10 景點實驗組 DFS 為 10/10，成本 659.4。預設 DFS 結果及計時可能因硬體而異。

若部署失敗，請先檢查 `app.py` 路徑、兩個 C++ 檔案、`requirements.txt`、`packages.txt` 是否在 GitHub repo 根目錄，並查看 Streamlit 的 Manage app / logs。


## 6. V2 更新：起點設定、地圖與卡片

已有部署的使用者只需替換 GitHub 根目錄的 `app.py`，並新增 `locations.py` 與 `map_view.py`（可選：更新 README.md、test_locations.py）。現有 C++ 和依賴清單均不需修改。推送後由 Streamlit 重新載入程式；如仍顯示舊版，可在 Manage app 中 Reboot。

- 指標卡片固定淺底深字，讓深色模式下的文字仍清楚。
- 起點名稱選單支援中英文關鍵字、常見別名，顯示 X/Y。預設仍是宮原眼科 (9,11)。
- 額外地標（高鐵台中站、科博館、台中國際機場、秋紅谷）使用 Haversine 直線距離，在有定位的資料庫景點中取最近者，再把該景點的模型 X/Y 傳給 C++。這些地標不增加候選景點數。不支援任意地址的自動地理編碼；若不在清單，可從地圖網站複製公共地標經緯度，再由「輸入地理經緯度」比對最近景點。
- 手動模型 X/Y 可保留原功能；同座標多個景點在 C++ 中相同，只能另外選擇地圖標記。找不到對應的地理位置時不製造假地圖座標。
- 地圖顯示每日顏色、景點順序（滑鼠懸停）、未安排景點、模型起點與原始出發地（若有）。不畫直線或導航路線。載入底圖需網路，無需 API key。
- 24 個景點已建立概略經緯度。原始 ID 83 (Lu Tung Night Market)、99 (Dihua Street Taichung)、116 (Qingshui Cliff Park)、120 (Dacun Orchard Trail) 無法可靠確認是台中何處，暫不定位，但仍正常參與演算法及顯示在行程表。若你有確切對照，可以直接補入 `locations.py` 的 GEO 字典。

### 位置資料參考

經緯度僅為約略位置（自行車道及商圈取代表點），不是精確入口。資料來源：

- 台中市政府觀光景點開放資料索引：https://data.gov.tw/dataset/85008 （下載端點此次無法讀取，未宣稱已匯入該資料集）
- 交通部觀光局景點資訊彙整（宮原眼科、第二市場、審計新村、逢甲、歌劇院、台中公園、草悟道、彩虹眷村、秋紅谷）：https://www.iot-sky.com/iot/scenicspot?sel_city=%E8%87%BA%E4%B8%AD%E5%B8%82
- 交通部觀光署（國美館、梧棲漁港、谷關、科博館、霧峰林家、亞洲大學美術館）：https://www.taiwan.net.tw/ 、 https://www.tad.gov.tw/m1.aspx?id=A12-00667&sNo=0001112 、 https://www.tad.gov.tw/m1.aspx?id=A12-00664&sNo=0001016
- 其他代表座標： https://data.bluezz.tw/c.php?id=47996 、 https://data.bluezz.tw/c.php?id=26675 、 https://www.flowerjs.com.tw/?page_id=3727 、 https://shaoweiwu088.pixnet.net/blog/posts/15343022541 、 https://en.wikipedia.org/wiki/Taichung_railway_station 、 https://en.wikipedia.org/wiki/Taichung_HSR_station 、 https://en.wikipedia.org/wiki/Chungyo_Department_Store 、 https://tw.near-place.com/park-lane-by-cmp-no-68-gongyi-road-west-district 、 https://www.tca.gov.tw/eng/index.php?code=list&ids=327
- 地圖底圖：© OpenStreetMap contributors，https://www.openstreetmap.org/copyright 。Plotly MapLibre Scattermap 說明：https://plotly.com/python/tile-map-layers/

### V2 自我測試

```bash
python test_locations.py
python test_backend.py
```

位置比對、輸入驗證、地圖圖表資料產生及原本 C++ 整合測試均已通過。此執行環境未安裝 Streamlit，因此尚未實際開啟瀏覽器檢查卡片渲染及線上底圖；部署後請確認。原本 DFS 五秒搜尋限制、Greedy 比較、時間軸、表格及匯出功能保持不變。
