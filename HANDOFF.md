# 交接：夜弦飛馳 1.11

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
- **1.11 草稿**（分支 `release/1.11`）：1.1 在使用者手機（V2454A）進重慶洪崖洞出現「畫面初始化失敗」。**原因未知**：電腦版用同樣順序（主畫面、台北、串流世界 → 重慶）都正常，ASan、驗證層、spirv-val 都乾淨，分塊沒超限，著色器大小幾乎沒變。1.11 只加保護：失敗兩次後這次執行不用光追（`plain`），第 4 次回主畫面，畫面顯示 `trouble()` 的原因文字。**下一步等使用者回報那行原因。**
- 1.1（分支 `release/1.1`）：
  - 全國地圖：遊戲中按地圖 → `openNation()` 開 `WorldPicker`（不是 RealMap），「附近街道」才開 RealMap。離線輪廓在 `Outline.java`。
  - 上岸閃屏有兩個原因：①陡岸被當成撞牆 → `flash` 全螢幕紅光；②`boosting` 的藍光和鏡頭在收起船身那一幀整個打開。現在 `RealDrive.h` 用 `dry`（離水秒數）1.5 秒內改成爬坡，`renderer.cpp` 的 `thrust` 漸進。台北模擬 120 次上岸，撞擊 30 → 3（剩的是真的撞到樓或路堤）。
  - 水岸：`RealMesh.h` 的 `shoreline()`、`WorldBuild.h` 把水面整平並讓陸地斜下去、`street.frag` 岸邊材質。綠色花紋只重現並修了一部分。
  - 效能紀錄加了 `above`（離地公尺）；欄位變了，舊紀錄檔會重新開始。
- 1.01（分支 `release/1.01`）：串流世界水上切船、城市地圖頁可拖動縮放。
- 1.0（分支 `release/1.0`）：0.83 和 0.84 併成這一版（使用者決定）。版號規則：小改 +0.01、中改進到下一個 0.1、大改進到下一個整數。
- 內容：瞬移（升降漸進、鏡頭不再跟著升降）、擾流板、雲上飛行、高空地面（深度改成反向 1 近 0 遠）、介面重疊、主畫面液態玻璃（post.frag 的 glassPane，params.y 傳位置）、全國地圖串流（World*.h、World.java、VectorTile.h）。
- 電腦上 44 項測試通過。
- 地圖包在分支 `maps`（index4.txt，10 座城市）。重慶在 `Preview/assets/yuzhong*.bin`。
- 省用量：步驟合併；輸出用 grep/tail 截短；分工時給到檔案和段落。

## 工具
`bash Tests/Tools/dev/setup.sh` 會把輔助腳本放到 /tmp。畫面和編譯看 `Tests/Host/README.md`。
- `/tmp/bld.sh` 編譯電腦版；`/tmp/v.sh 名稱 x,z,朝向,時速?,離地 6:時刻:天氣 0 跳過幀` 出一張 `/tmp/v_名稱.png`；`/tmp/tm.sh` 量每幀毫秒；`/tmp/all.sh` 跑 43 項測試。
- `/tmp/e1.py` 的 `sub(檔案,[(舊,新)])` 精確取代；提交前跑 `/tmp/eol.py` 保留換行格式。
- `/tmp/pk/go.sh fs ld ap`：高速飛行、降落、自動駕駛模擬。`/tmp/auditc 城市.bin -v`：穿模檢查。
- Java：`bash Tests/Tools/dev/java.sh`，要 0 個錯誤。
- `Tests/Tools/dev/seq.sh 名稱 x,z,朝向,時速,離地 幀數 跳過` 逐幀畫一段駕駛（城市包解到 /tmp/pack/d），`lum.py` 找閃光；`CRUISE=` 定速、`TRACE=1` 印狀態。
- `Game` 必須能直接複製存檔（trivially copyable），不能放 vector。

## 下一步
1. 等使用者回報 1.1：上岸還閃不閃、全國地圖好不好拖、岸邊樣子。
2. 幀數（還沒處理，使用者在意）：1.0/1.01 紀錄（V2454A，2376×1080）台北市區 16–28 FPS；高空 13–20 FPS、GPU 一幀 50–70 ms（使用者確認那段在高空），其中 `gpuDepthMs` 從 1–2 升到 19、`gpuSkyMs` 從 1–2 升到 18。CPU 不忙，不是過熱。先查高空時遠景頂點和雲。
3. 手工城市很陡的岸仍是大平面；近看泡沫有點塊狀。遠景頂點在板橋已用到 494,634／498,400，不能再加。
4. 已知問題：約 9 公里看雲有格子紋；遠處水面有色階；世界模式移動原點時會頓一下；Gazetteer.java 的座標是憑記憶寫的、沒核對；玻璃只做了主畫面。

## 踩過的坑
- 子代理的修改腳本沒有先 `cd` 到自己的工作夾，改到主資料夾。分工時要寫明絕對路徑。
- `/home/claude/repo` 是主資料夾的捷徑。
- 本地 javac 有 Boost.java 的錯誤時，後面的檢查（例如沒接 IOException）不會跑，打包才爆。要先把 Boost 缺的兩個呼叫暫時拿掉再編一次。
