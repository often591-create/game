# 交接：夜弦飛馳 1.82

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
- **1.82 草稿**（分支 `release/1.82`），手機上還沒驗證：
  - 1.81 紀錄的 way 欄全空：使用者手機進真實城市時 `rt` 起不來，`create` 第二次嘗試連 `pairs`（著色率）也一起關掉。所以 1.7–1.81 在真實城市**從來沒有成對著色**，之前「2×2 變慢」的懷疑不成立；1.7 的進步只來自小著色器。現在分三次：光追＋成對、只有成對、都沒有。
  - 紀錄的 `gpuAsMs`（沒光追時）：十位 1＝成對可用，個位＝前面失敗幾次。光追失敗原因會在畫面上提示一次，原因還不知道。
  - 1.81 紀錄（賽里木湖，湖邊）：貼地約 52 FPS、gpuOpaque 15 ms；8,000 公尺 59 FPS、10.5 ms。近處約 2–5 萬、遠處 1.5–6 萬頂點，高空近處是 0 仍要 10 ms，所以瓶頸是**每個像素的計算**，不是頂點。下一步：看 way0／way2 差多少，再決定遠景快取。
- **1.81 草稿**（分支 `release/1.81`），手機上還沒驗證：
  - 1.8 紀錄（賽里木湖，新疆）：沒有變快。正常速度高飛 22–30 FPS、gpuOpaque 29–41 ms；載入範圍外也要 9–10 ms（1.72 同樣情況 3.5–4）。地區不同（高山），還不能斷定是 2×2 著色率害的。快轉時 CPU 80–117%、4.5–5.8 W。
  - 所以讓手機自己量（`Choice::flat`、`plain`）：way0＝1.7 的固定成對（`still`）、way1＝每像素各算、way2＝遠處 2×2（`lean`）。沒光追時紀錄的 `way0Ms/way1Ms/way2Ms/way` 就是這三種；`gpuDynamicMs`、`gpuWorldMs` 是近處、遠處畫了幾千個頂點（不是毫秒）。下一步先看這幾欄，再決定要減頂點還是減像素。
  - 雲圖在位移超過 260 公尺時整張重畫，所以飛快時分三次畫完全沒用到；放寬到 2,600 公尺。
  - 「自駕省電」（預設開）：自動駕駛時地面 40 幀、飛行或快轉 30 幀。超過 1,500 m/s 時每兩塊圖磚才重做一次地圖。
  - 電腦的 lavapipe 沒有著色率；`PAIRS=1` 只假裝有，用來測流程，量不出效果。
- **1.8 草稿**（分支 `release/1.8`）：
  - **快轉**（自動駕駛時 2／4／8 倍，`FAST`、`hasten`）：整個模擬跑快；`hurry` 在快到已載入地圖邊緣時自動放慢。
  - **時速、里程、時鐘一致**：真實地圖放大 2 倍（`Real::Wide`），所以以前里程只有時速的一半。離地 250–700 公尺起 `stretch` 1→2 補回；自動駕駛、導航中或高飛時時鐘照里程走（`linked`/`advanceDay`），平常仍是 1 小時一天。地面正常速度仍走一半，改了會轉不了彎。
  - **遠處的路不再斷掉**（`Skyline.h` 的 ways）：整條路簡化後在格線切開，大路（kind<3）畫到地圖邊緣並往外直延 8 公里；貼地也畫 14 格內的路；顏色改深才看得出來。頂點上限 `maxRoad` 564000，東京／大阪約用到 504,000。
  - **低飛**：關光追且支援時，260 公尺外的方塊用 2×2 著色率（`Visibility::Far`、`share()`、`lean.ray`）；**雲**：上方雲圖分三次畫進另一半，畫好才換，再依視差重投影（`CloudPass::aboveShown`、`aboveTap`）。省多少只能看手機的 gpuOpaqueMs／gpuPrepMs。1.72 紀錄：小樽 30–400 公尺 29–33 FPS、gpuOpaque 26–31 ms；8,848 公尺雲 3–7.7 ms。
  - **遊戲內更新**（`Update.java`）：只看得到已發布的版本，草稿看不到；核對 SHA-256，再交給 Android 安裝。還沒在手機上試。
  - 掃過 42 個城市包：主要道路在地圖中間真正斷掉、前方又有路的共 168 處，多半隔 100 公尺以上（隧道或圖資如此），沒有改。圖磚模式的接縫還沒掃（雲端抓不到圖磚）。
- **1.72 草稿**（分支 `release/1.72`），手機上還沒驗證：導航和自動駕駛接在一起。以前兩套互不相通，開自動駕駛只會沿原方向開。
  - `renderer.cpp` 的 `guide()` 每 0.2 秒把導航目的地交給 `Pilot.h` 的 `pilotTo`（`goal`=`Guided` 9000）；路線用同一個 `Guide::plan`，所以和地圖上畫的一樣。反方向會先掉頭；開著時換目的地會跟著換；結束導航就沿路開（`pilotFree`）。
  - 目的地在還沒載入的地圖外：開到路網邊緣（`partial`），新地圖進來時 `realMoved` 保留目的地和手選高度，重新規劃。空中是朝目的地直飛，到了盤旋。
- **1.71 草稿**（分支 `release/1.71`），手機上還沒驗證：自動駕駛水陸空都開到車子的極速（`Pilot.h`，測試 `Tests/PilotTests.cpp`，渝中實測）。
  - 路上：速度只受彎道（`bendAt`：7/20/55 公尺三種半徑，橫向和坡頂）、煞車距離和路寬限制，不再看路的速限；鯤鵬直路 600，渝中平均約 172 km/h。前面 4.5 秒內的車靠邊讓路（`ours`/`yieldLane`），它走內線或路中間。過坡頂騰空會自己落回路上（`aloft`=false）。
  - 水上：`sail` 挑最開闊的方向，約 400；快到岸先減速。
  - 空中：自己爬到約 7,000 公尺才有 2,000 以上（`soar`）；按升降後改守那個高度；去地點時按距離決定高度和減速，城內短程約 1,000。
- **1.7 草稿**（分支 `release/1.7`），使用者手機跑過（台北、福州、新竹）：
  - 紀錄平均：城裡貼地 39 FPS、gpuOpaque 23 ms；低飛（1,000 公尺以下）33 FPS、29 ms，最慢；2–9 公里 51 FPS；10 公里 54 FPS，但 gpuPrep（雲）4–8 ms。22:03–22:05 在 10 公里有一段 39 FPS、gpuOpaque 17 ms（平常 9），原因未查。75–135 ms 的卡頓 15 次，多在開始或換地方。下一步：低飛，再來是雲。
  - **使用者手機的光追是關的（紀錄 `rt`=0，1.0 時是 2）**：1.7 紀錄裡霓虹城市 `rt`=2、真實城市全是 0，所以比較像進真實城市時光追沒啟動成功（未證實）。所以 `pictures`/`choices`（四種畫法）對他沒有作用。1.7 起關光追時用 `lean`（`bare_road/solid/water.spv`，`withMap`=-1）+ 2×1、2×2 著色率；沒有加深度預畫，因為高空頂點成本很大、Adreno 有 LRZ。電腦（lavapipe）量不出差別，要看手機紀錄的 gpuOpaqueMs。對照用 `NORAYS=1 DENSE=1`。
  - 1.6 手機紀錄（長沙）：貼地約 28 FPS、gpuOpaque 約 33 ms；6,400 公尺 39 FPS、gpuOpaque 14 ms（1.5 時 26 FPS、約 33），但 gpuPrep（雲層小圖）9 ms，所以 1.7 縮成 592×268、14 步。
  - 開場：`Film.java` 播 `opening.mp4`，字在 `Opening.over`。重拍：`Tests/Tools/dev/film.sh` → `film_join.sh`；場景時間和 `Opening.SCENE/FILM` 要一致。
- 1.6 草稿（分支 `release/1.6`），手機上還沒驗證：
  - 地標表 `Sights.h` + `SightsChina.inc`（113）、`SightsAsia.inc`（89），造型 `SightsChina.h`（21–60、101–120）、`SightsAsia.h`（61–100）。執行時放進全國地圖和精緻城市，不用重包城市；新的精緻城市要在 `SightsTowns.inc` 加一列。只做開車看得到的（憑常識判斷，沒有量）。遊戲畫面裡只看過天安門和鄭州千璽廣場。OSM 找不到、沒放的：國貿三期、山海關、東方之門、廈門雙子塔、長沙IFS、中信廣場、海雲台LCT、新竹車站等。
  - GPU：`CloudPass::above`（雲層陣列的第 4 層，864×392）+ `Clouds.glsl aboveTap`；`street.frag` 的 `coarse/rougher`。電腦上高空一幀約少三成（雜訊大）。使用者要的是減少 GPU 工作量和耗電，不是拉高頻率、不是降解析度，額度也要省。下一步是貼地：還沒改善。量法：主機版 `TIMES=1`。
- 1.51 草稿（分支 `release/1.51`），手機上還沒驗證：馬赫環改成 `CraftGear.h diamonds`（火焰裡的實心亮斑，只有鯤鵬 T1、超過 1 馬赫）。空心光圈和白色氣流已刪，使用者不要，別再加回來。
  - 使用者 1.5 的效能紀錄（廈門到金門，2376×1080）：貼地 33、爬升下降 24、高空 26 FPS；GPU 算出來一直約 100%，CPU 約 30%（一個核心算 100%），沒過熱。GPU 時間約 85% 花在實體（gpuOpaqueMs 27–35），天空和雲 2–8 ms。
- 1.5 草稿（分支 `release/1.5`），手機上還沒驗證：
  - 「直接做全國」：主畫面 `T_ATLAS` 改成全國地圖（`openCountry()`），霓虹城的地圖改由點小地圖打開。
  - 出城無縫：`Main.watchWorld` 接近邊緣時先下載，再用 `worldPrime` → `WorldStream::prime/ahead` 在背景做好；離開邊緣 60 公尺就換。電腦模擬（`CROSS=` 見 Tests/Host/main.cpp）換圖那一幀 2.3 秒 → 0.8 秒（平常一幀 0.25 秒），位置誤差約 1 公尺。進精緻城市時改成讀完才算位置，不會跳回去。
  - 馬赫：`RealDrive.h mach()`、`Main.watchMach`、`Effects.boom`。1 馬赫要在高空才到得了（低空最快 1,000 km/h）。使用者 1.4 實測最快 2,154 km/h。
- 1.4（分支 `release/1.4`），手機上還沒驗證：
  - 0 號車「鯤鵬 T1」（`Preview/Kunpeng.h`，形狀和所有可動部位都由 `Pose` 從遊戲狀態算出；舊的 `sportsCar` 已刪）。用 `bash Tests/Tools/dev/carview.sh 名字 wing sweep hull bubble` 幾秒就能看六個角度。速度在 `RoadSim.h` 的 `profile()`（真實世界 600，霓虹城和自動駕駛用舊值，否則自動駕駛和賽事測試會壞）、`RealDrive.h` 的 `soar()`、`sweep`；急彎限速和風扇抓地力在 `freeStep`。
  - 全國生成（`WorldTown.h`）：每 250 公尺一格評分，決定放什麼房子。高速公路護欄只畫、不擋車（怕把人關在裡面）。
  - 地標 8–20 號藏在 `Building::seed` 高位，舊版 App 會畫成普通房子。
  - 空曠地區現在接近頂點上限（天際線 494,808 / 501,600），手機幀率要看。
- 1.3（分支 `release/1.3`），手機上還沒驗證：`RealDrive.h` 的 `bubble`（超空泡，`cavityTop()`）、`Spray.h` 的氣泡外皮（kind 118）、`Motor.java` 的 `hush`（靜音內艙）、`Main.java` 的 `look/relook` 和 `renderer.cpp` 的 `around/above`（環繞鏡頭）。
- 1.21（分支 `release/1.21`）：1.2 的「導航到這裡」完全沒反應，因為 `WorldPicker.GUIDE=3` 和 `IN=3`（放大鍵）撞號。新按鈕一定要用模擬觸控按過，不能只編譯。
- 1.2（分支 `release/1.2`）：
  - 導航：`Source/NeonDrive/Guide.h`（A*，3 ms 左右；超出地圖就朝目標走到邊緣，換圖後重算）→ `renderer.cpp` 的 `guide()` → `Main.java` 的 `guideLine/guideOn/watchGuide`、`WorldPicker` 的「導航到這裡」。測試 `Tests/GuideTests.cpp`。
  - 城市名單改讀 `index5.txt`，多一欄「經度,緯度,西,東,南,北」，`Towns.read` → `World.known`。加城市：`cities.py`、`towns/spots/*.txt` → `fetch_city.py` → `dev/mk.sh` → `find_spots.py` → `PlaceStarts.cpp` → `dev/towns.sh` → `dev/publish_towns.py` → 推 `maps`。不用更新 App。
  - 串流世界穿模（使用者回報）：`WorldBuild.h` 三段：重疊道路拉到同高／橋抬高隧道壓低、地面壓到最低的路以下、擋路的房子刪掉。用 `Tests/Tools/AuditWorld.cpp` 量：埋路 1–7% → 約 0，互穿 0.2–0.9% → 約 0.1%。
- 1.11：1.1 進重慶出現「畫面初始化失敗」，**原因一直沒找到**；1.11 加了保護（兩次失敗後不用光追、第 4 次回主畫面、顯示原因），使用者說 1.11 進得去了。還沒確認有沒有出現「已用簡化畫面繼續」。
- 1.1（分支 `release/1.1`）：
  - 全國地圖：遊戲中按地圖 → `openNation()` 開 `WorldPicker`（不是 RealMap），「附近街道」才開 RealMap。離線輪廓在 `Outline.java`。
  - 上岸閃屏有兩個原因：①陡岸被當成撞牆 → `flash` 全螢幕紅光；②`boosting` 的藍光和鏡頭在收起船身那一幀整個打開。現在 `RealDrive.h` 用 `dry`（離水秒數）1.5 秒內改成爬坡，`renderer.cpp` 的 `thrust` 漸進。台北模擬 120 次上岸，撞擊 30 → 3（剩的是真的撞到樓或路堤）。
  - 水岸：`RealMesh.h` 的 `shoreline()`、`WorldBuild.h` 把水面整平並讓陸地斜下去、`street.frag` 岸邊材質。綠色花紋只重現並修了一部分。
  - 效能紀錄加了 `above`（離地公尺）；欄位變了，舊紀錄檔會重新開始。
- 1.01（分支 `release/1.01`）：串流世界水上切船、城市地圖頁可拖動縮放。
- 1.0（分支 `release/1.0`）：0.83 和 0.84 併成這一版（使用者決定）。版號規則：小改 +0.01、中改進到下一個 0.1、大改進到下一個整數。
- 內容：瞬移（升降漸進、鏡頭不再跟著升降）、擾流板、雲上飛行、高空地面（深度改成反向 1 近 0 遠）、介面重疊、主畫面液態玻璃（post.frag 的 glassPane，params.y 傳位置）、全國地圖串流（World*.h、World.java、VectorTile.h）。
- 電腦上 44 項測試通過。
- 地圖包在分支 `maps`（1.2 起讀 index5.txt；index4.txt 給舊版）。重慶在 `Preview/assets/yuzhong*.bin`。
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
1. **幀率**：使用者手機（V2454A，2376×1080）在台北 16–28、高空 13–20 FPS，GPU 是瓶頸。先查高空（gpuDepth 和 gpuSky 各約 18 ms），再查城市。
   之後：鐵路和車站（圖磚裡有，還沒做）、真正潛到水面下、鯤鵬 T1 收到手機回饋後再修。
2. 幀數（還沒處理，使用者在意）：1.0/1.01 紀錄（V2454A，2376×1080）台北市區 16–28 FPS；高空 13–20 FPS、GPU 一幀 50–70 ms（使用者確認那段在高空），其中 `gpuDepthMs` 從 1–2 升到 19、`gpuSkyMs` 從 1–2 升到 18。CPU 不忙，不是過熱。先查高空時遠景頂點和雲。
3. 手工城市很陡的岸仍是大平面；近看泡沫有點塊狀。遠景頂點在板橋已用到 494,634／498,400，不能再加。
4. 已知問題：約 9 公里看雲有格子紋；遠處水面有色階；世界模式移動原點時會頓一下；Gazetteer.java 的座標是憑記憶寫的、沒核對；玻璃只做了主畫面。

## 踩過的坑
- 子代理的修改腳本沒有先 `cd` 到自己的工作夾，改到主資料夾。分工時要寫明絕對路徑。
- `/home/claude/repo` 是主資料夾的捷徑。
- 本地 javac 有 Boost.java 的錯誤時，後面的檢查（例如沒接 IOException）不會跑，打包才爆。要先把 Boost 缺的兩個呼叫暫時拿掉再編一次。
