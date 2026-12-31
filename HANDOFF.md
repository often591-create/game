# 交接：夜弦飛馳 0.82 → 0.83／0.84

給接手的 Claude。使用者用繁體中文，要白話、短、誠實。只需要看本檔和 docs/FILES.md（檔案地圖），不必回頭讀更早的對話或舊版紀錄。

## 規則
- 每做完一項，說下一項要多久，抓保守。做到一半的更新不必一直報。
- 可以直接改，不必逐項問。先畫質和 60 FPS，不用補幀。不能省測試。
- 每版：分支 `release/0.xx` 推一次就會打包並建立**草稿**。草稿由使用者自己按 Publish release，不要代按。最後附草稿編輯頁（html_url 的 `/tag/` 換 `/edit/`）和 APK 連結 `https://github.com/often591-create/game/releases/download/v0.xx/NeonDrive-Vulkan-0.xx.apk`。
- 這個倉庫是公開的：簽章檔、receiver.pem、clients.json、配對碼、私人效能報告都不能放進來。不要在聊天要密碼或金鑰。
- 這裡沒有手機，手機幀數、手感、聲音都沒驗證，要直說。
- 使用者貼的效能紀錄只看最近兩版。`version` 欄篩選後再讀，不要整份讀。

- 每版收工前更新本檔和 docs/FILES.md，推到 `work/next`（使用者要求，見 CLAUDE.md）。

## 現況
- 0.82 草稿已建好並核對（commit 3f0bff2），使用者已在手機上玩。
- 地圖包在分支 `maps`（index4.txt，10 座城市）。重慶在 `Preview/assets/yuzhong*.bin`。
- 省用量：步驟合併，一次改多處再編譯；輸出用 grep/tail 截短；長指令用 nohup。

## 工具
`bash Tests/Tools/dev/setup.sh` 會把輔助腳本放到 /tmp。畫面和編譯看 `Tests/Host/README.md`。
- `/tmp/bld.sh` 編譯電腦版；`/tmp/v.sh 名稱 x,z,朝向,時速?,離地 6:時刻:天氣 0 跳過幀` 出一張 `/tmp/v_名稱.png`；`/tmp/tm.sh` 量每幀毫秒；`/tmp/all.sh` 跑 43 項測試。
- `/tmp/e1.py` 的 `sub(檔案,[(舊,新)])` 精確取代；提交前跑 `/tmp/eol.py` 保留換行格式。
- `/tmp/pk/go.sh fs ld ap`：高速飛行、降落、自動駕駛模擬。`/tmp/auditc 城市.bin -v`：穿模檢查。
- Java 用 `/tmp/aa.jar` 編譯檢查，只有 `Boost.java` 的 WorkDuration 會報錯，屬正常。
- `Game` 必須能直接複製存檔（trivially copyable），不能放 vector。

## 0.83：先修這些
1. **上升／下降瞬移**：低空按上升會往上跳一下、按下降會往下跳一下。`RealDrive.h` 的 `craft`、`realStep`（`climb<0&&clear<30` 切換、`need`、回應 9/5.5/3.8），以及鏡頭 `eyeY`、`sim.fall`、`realPitch`、`nose`。要平滑。
2. **擾流板照真飛機**（NASA、Wikipedia）：兩邊同升＝減速或下降；只升一邊＝往那邊滾轉，轉彎時小幅；落地後地面擾流板立刻全開壓住機身並幫助煞車；加速時收起。現在在 `CraftGear.h` 的 `brakes` 和 `renderer.cpp` 的 `airbrake`。
3. **高空一片灰**：一萬公尺看下去地面只有灰色，遠方地塊是看得到直角邊的方塊，河是鋸齒。
4. **上海離地約 3600 公尺看下去，地面被一片白色蓋住**，推測是低地的水面和地面搶深度（`RealMesh.h` 的 `earth` 在 `a.y<1` 加水面）。
5. **雲永遠在頭上**，飛不到雲上面。
6. 介面：「自動」按鈕被時鐘壓到（2376×1080）；「1004」壓到 km/h；地圖外小地圖空白。
7. 幀數：上海南北高架路 40–42、重慶陝西路／打銅街 40–47（900p，GPU 約 19–23 ms）。

## 0.84：整個中國＋台灣、日本、韓國
使用者要那些地方的**所有區域**，飛到哪抓到哪，重點是抓得快。使用者可以接受 10 小時。
- 來源（手機直接連，已實測可用）：道路、房子、水域、土地 `https://tiles.openfreemap.org/planet`（TileJSON 給目前的網址；z14 向量格，OpenMapTiles 格式，extent 4096，transportation 有 class/ramp/oneway/brunnel/layer，building 有 render_height）。地形 `https://elevation-tiles-prod.s3.amazonaws.com/terrarium/{z}/{x}/{y}.png`。要標示 OpenFreeMap、OpenMapTiles、OpenStreetMap 出處和地形資料出處。
- 實測 7×7 格（約 15×15 公里）：東京 17.4 MB、上海 3.9、西安 3.7、四川山區 1.3。時速 1000 每約 15 秒一排，最密 2.5 MB。
- 抓取：照方向和速度提早抓前方、同時 12 條、由粗到細、存手機、選地點時先抓。
- 作法構想：每格各自算出結果且算法固定，格子邊界的高度用地形決定，相鄰格才接得上；`City` 由附近的格合併而成，背景組好再一次換上，座標沿用，太遠才重新定原點。現在的遊戲長度是真實的 2 倍（Wide）、高度 1.3 倍（Tall）。
- 很多城市沒有房子資料（烏魯木齊、拉薩、重慶合川的抽樣各 1 棟）：照街道自動生成，要跟使用者說那不是真的。
- 11 座做好的城市保留，進到範圍內優先用它們。
- 要有全國地圖選點、搜尋城市。
- **使用者已決定（2026-12-31）：0.83 和 0.84 併成一個大更新，版號 1.0。** 先修上面 7 項，再做大地圖。版號規則：小改 +0.01、中改進到下一個 0.1、大改進到下一個整數。
