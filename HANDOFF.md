# 交接：夜弦飛馳 1.01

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
- **1.01 草稿**（分支 `release/1.01`）：修使用者手機回報的兩項。①串流世界河面高於基準時不切船（原本條件 `alt<.2`，且 `afloat` 把低地抬到 -.38）；②`RealMap` 城市地圖頁沒有拖動，加了單指拖動、雙指縮放（Java 只編譯過）。
- 1.0（分支 `release/1.0`）：0.83 和 0.84 併成這一版（使用者決定）。版號規則：小改 +0.01、中改進到下一個 0.1、大改進到下一個整數。
- 內容：瞬移（升降漸進、鏡頭不再跟著升降）、擾流板、雲上飛行、高空地面（深度改成反向 1 近 0 遠）、介面重疊、主畫面液態玻璃（post.frag 的 glassPane，params.y 傳位置）、全國地圖串流（World*.h、World.java、VectorTile.h）。
- 電腦上 44 項測試通過。使用者手機已跑過串流世界（1.0）；1.01 的兩項**手機上沒驗證**。
- 地圖包在分支 `maps`（index4.txt，10 座城市）。重慶在 `Preview/assets/yuzhong*.bin`。
- 省用量：步驟合併；輸出用 grep/tail 截短；分工時給到檔案和段落。

## 工具
`bash Tests/Tools/dev/setup.sh` 會把輔助腳本放到 /tmp。畫面和編譯看 `Tests/Host/README.md`。
- `/tmp/bld.sh` 編譯電腦版；`/tmp/v.sh 名稱 x,z,朝向,時速?,離地 6:時刻:天氣 0 跳過幀` 出一張 `/tmp/v_名稱.png`；`/tmp/tm.sh` 量每幀毫秒；`/tmp/all.sh` 跑 43 項測試。
- `/tmp/e1.py` 的 `sub(檔案,[(舊,新)])` 精確取代；提交前跑 `/tmp/eol.py` 保留換行格式。
- `/tmp/pk/go.sh fs ld ap`：高速飛行、降落、自動駕駛模擬。`/tmp/auditc 城市.bin -v`：穿模檢查。
- Java 用 `/tmp/aa.jar` 編譯檢查，只有 `Boost.java` 的 WorkDuration 會報錯，屬正常。
- `Game` 必須能直接複製存檔（trivially copyable），不能放 vector。

## 下一步
1. 等使用者回報 1.01：水上切船、地圖拖動縮放；瞬移、玻璃面板也還沒收到回報。
2. 幀數（還沒處理）：1.0 紀錄（V2454A，2376×1080）台北市中心約 25 FPS；板橋一帶有一段 13–20 FPS、GPU 一幀 50–70 ms，CPU 不忙、電池最高 30°C。那段每 10 秒移動約 3 公里，推測在高空（紀錄沒有高度欄，使用者還沒確認）。分項 GPU 計時在這支手機不可靠（world=0）。下一步：紀錄加高度，量高空畫面。
3. 使用者嫌岸邊難看：水面是 62.5 m 格點切的，沒有河岸過渡。右下水面有方格紋、左側有綠色花紋，未查。
4. 已知問題：約 9 公里看雲有格子紋；遠處水面有色階；世界模式移動原點時會頓一下；Gazetteer.java 的座標是憑記憶寫的、沒核對；玻璃只做了主畫面。

## 踩過的坑
- 子代理的修改腳本沒有先 `cd` 到自己的工作夾，改到主資料夾。分工時要寫明絕對路徑。
- `/home/claude/repo` 是主資料夾的捷徑。
- 本地 javac 有 Boost.java 的錯誤時，後面的檢查（例如沒接 IOException）不會跑，打包才爆。要先把 Boost 缺的兩個呼叫暫時拿掉再編一次。
- 1.0 草稿已由 GitHub 打包成功（commit afe8017），等使用者按 Publish。
