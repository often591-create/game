# 檔案地圖：哪個檔案在做什麼

手機上跑的是 `Preview/`（Vulkan 畫面＋Android 介面）加上 `Source/NeonDrive/*.h`（遊戲規則）。`NeonMode.*`、`EngineVoice.*`、`DriveTelemetry.*`、`PhotoJournal.*`、`Content/`、`Config/` 是舊的 UE 版，維持 0.15，不用動。

## 真實城市
| 檔案 | 用途 |
|---|---|
| `Source/NeonDrive/RealCity.h` | 城市資料格式與讀取：地面高度、道路、房子、碰撞、地點清單 `Places`（順序要和 RealMap.java 相同） |
| `Source/NeonDrive/Guide.h` | 導航：找路、下一個轉彎、走錯重算；測試在 `Tests/GuideTests.cpp` |
| `Source/NeonDrive/RealDrive.h` | 在城市裡開車、開船、飛行：上升下降、降落、撞牆、AI 車流 |
| `Source/NeonDrive/Pilot.h` | 自動駕駛：找路、跟車、換道、空中盤旋 |
| `Preview/RealMesh.h` | 把城市變成三角形：地面、道路、隧道、房子、路燈、樹 |
| `Preview/Skyline.h` | 遠方看到的地形、樓、路網 |
| `Preview/RealRail.h` | 高架鐵路、列車、長江索道 |
| `Preview/Landmarks.h` | 各城市地標塔；第 8 種起的編號存在 `RealCity.h` 的 `Building::own()`，舊版 App 會改畫替代的樣子（`real_city.py` 的 `INSTEAD`） |
| `Source/NeonDrive/Sights.h`、`SightsChina.inc`、`SightsAsia.inc` | 全國地標清單（真實經緯度、尺寸、朝向）和擺放規則；手工城市在讀檔時、大地圖在 `WorldBuild.h` 放進去，城市包不用重做 |
| `Source/NeonDrive/SightsTowns.inc` | 手工城市的編號、中心和範圍；新增城市要補一行，否則那座城市不會有清單裡的地標 |
| `Preview/SightsChina.h`、`SightsAsia.h` | 清單地標的造型（21–60、101–120；61–100），由 `Landmarks.h` 的 `landmark()` 呼叫 |
| `Tests/Tools/sights_find.py`、`sights_cn.txt` | 從 OpenStreetMap 查地標位置，產生 `SightsChina.inc` 和查不到的清單 |
| `Tests/SightsTests.cpp`、`Tests/Tools/dev/sightview.sh`（`sightview.cpp`） | 地標測試；不用 Vulkan 幾秒畫出地標造型 |
| `Preview/Walkers.h` | 行人 |
| `Preview/Toppled.h` | 撞倒的路燈和樹 |
| `Preview/src/RealMap.java` | 地圖頁：城市分頁、地點、出發、自動開過去 |
| `Preview/src/Towns.java` | 從 GitHub `maps` 分支下載城市 |
| `Tests/Tools/fetch_city.py` → `real_city.py` → `ClearStreets.cpp` → `real_rail.py` → `pack_town.py` | 做一座城市的順序；座標在 `cities.py`，地點在 `towns/` |
| `Tests/Tools/AuditCity.cpp` | 全圖穿模檢查 |
| `Tests/Tools/AuditWorld.cpp` | 同上，掃邊開邊生成的地區 |
| `Tests/Tools/find_spots.py`、`PlaceStarts.cpp`、`towns/spots/`、`dev/towns.sh`、`dev/publish_towns.py` | 新城市的出發點、預覽圖、打包、上架到 `index5.txt` |

## 大地圖（中國、台灣、日本、韓國）
| 檔案 | 用途 |
|---|---|
| `Source/NeonDrive/VectorTile.h` | 讀向量圖磚（protobuf） |
| `Source/NeonDrive/WorldBuild.h` | 把圖磚和地形做成 `City`：道路、橋、水、房子、缺資料處的假房子 |
| `Source/NeonDrive/WorldTown.h` | 大地圖的街景規則：各國沿街的房子、街廓裡成排的住宅和廠房、村子、沒資料時的樓高；只有數字，擺放在 WorldBuild |
| `Preview/WorldStream.h` | 跟著玩家在背景組下一塊地圖、換上、重新定原點 |
| `Preview/src/World.java` | 下載和快取圖磚、地形；11 座精緻城市的範圍 |
| `Preview/src/WorldPicker.java`、`Gazetteer.java` | 全國地圖選點、搜尋、內建地點表（座標、名字先後） |
| `Preview/src/Outline.java` | 全國地圖沒有圖磚時的陸地輪廓（Natural Earth，公有領域；只有陸地，不含國界） |
| `Preview/src/Update.java` | 遊戲內更新：找已發布的新版、下載、核對、安裝 |
| `Tests/PilotTests.cpp` | 自動駕駛在路上、水上、空中的極速、平均、碰撞和抵達，以及有沒有照導航路線走；`TR=1` 印出每次碰撞的位置 |
| `Tests/DomePlanTests.cpp` | 天空圖在各種速度下都畫得完，不會畫到一半丟掉 |
| `Tests/WorldMapTests.cpp`、`Tests/Tools/dev/fetch_world.py` | 大地圖測試和抓測試圖磚；`Tests/Host` 用 `WORLD=資料夾,經度,緯度` 出圖 |
| `Tests/Tools/dev/carview.cpp`、`carview.sh` | 不用 Vulkan 畫出鯤鵬 T1 的六個角度，改外形時用 |
| `Source/NeonDrive/SightsAsia.inc` | 台灣、日本、南韓地標的位置和大小；由下一列的腳本產生，不要手改 |
| `Tests/Tools/sights_asia.txt`、`sights_find_asia.py` | 地標名單和向 OpenStreetMap 查座標（`look` 查、`table` 產生表） |
| `Preview/SightsAsia.h` | 上述地標的造型，61–100 號，一號是一族，由長寬高決定樓層、顏色和屋頂 |
| `Tests/Tools/dev/sightview.cpp`、`sightview.sh` | 不用 Vulkan 把多個地標畫在一張圖上 |
| `Tests/SightsAsiaTests.cpp` | 檢查這張表和每一號造型的大小、頂點數 |
| `Tests/Tools/dev/touch.sh`（`touch/`） | 用假的 Android 類別把全國地圖頁的每個按鈕按一遍；加了新按鈕一定要跑 |

## 車和駕駛
| 檔案 | 用途 |
|---|---|
| `Source/NeonDrive/RoadSim.h` | 核心 `Game`：每一步的更新、油門煞車倒車。會存檔，必須是可直接複製的資料 |
| `Source/NeonDrive/Chassis.h` | 輪胎抓地、甩尾 |
| `Source/NeonDrive/Gearbox.h` | 檔位和轉速 |
| `Source/NeonDrive/CarMotion.h` | 車身傾斜、鏡頭跟隨（只影響畫面） |
| `Source/NeonDrive/DrivePose.h`、`Headlights.h` | 把車擺到路上的位置和方向；遠近燈自動切換 |
| `Source/NeonDrive/Combat.h`、`Preview/WarPaint.h` | 武器、損傷；凹痕、火、煙 |
| `Source/NeonDrive/NearMiss.h`、`Race.h`、`Stage.h`、`Sprint.h`、`Duel.h`、`Pace.h` | 貼身超車、賽事、區間計時、400 公尺、對決、最佳紀錄 |
| `Source/NeonDrive/Production.h`、`Preview/Garage.h`、`CarCache.h` | 車輛外型 |
| `Preview/CraftGear.h` | 船身、機翼、引擎、擾流板、機腹燈 |
| `Preview/Kunpeng.h` | 0 號車「鯤鵬 T1」三棲神車：外殼曲面、收進車身的機翼、三角翼、水舵、風扇、噴口、空泡器，全部由遊戲狀態決定 |

## 原本的虛構世界
| 檔案 | 用途 |
|---|---|
| `Source/NeonDrive/World.h`、`TileSpace.h`、`Bends.h`、`Wild.h` | 無限道路、很遠也準的座標、彎道、野外 |
| `Countryside.h`、`Harbour.h`、`Highland.h`、`Northern.h`、`Neighbourhood.h`、`Plaza.h`、`Pavement.h` | 各區景物 |
| `Scenic.h`、`TrafficClock.h` | 風景收藏、各時段車流 |
| `WorldTypes.h`、`DriveVertex.h` | 共用的小型資料型別、頂點格式 |
| `Preview/Tour.h`、`TourMesh.h` | 線上路線巡遊 |

## 畫面
| 檔案 | 用途 |
|---|---|
| `Preview/renderer.cpp` | Vulkan 主程式：每幀流程、鏡頭、按鍵和指令、回傳給介面的數值 |
| `Preview/street.frag`、`street.vert` | 地面、房子、樹葉、水、夜燈、光追反射；`LAND_ONLY`、`WALL_ONLY`、`TOWN_ONLY` 等編成小著色器 |
| `Preview/post.frag` | 調色、拍照景深 |
| `Preview/post.vert`、`city.comp` | 全螢幕三角形、畫面前的計算著色器 |
| `Preview/Mesh.h`、`SignGlyphs.h` | 虛構世界的地圖格和植物模型、招牌字形 |
| `Preview/Clouds.glsl`、`CloudField.glsl`、`CloudChannels.h`、`CloudPass.h`、`DomePlan.h`（天空圖每幀畫多少）、`Air.h`（天色和陽光，每幀算一次）、`cloud.vert`、`skycopy.frag` | 雲和天空 |
| `Preview/SunMap.h`、`sun.vert`、`LightCache.h`、`light.comp`、`BeamLayers.h`、`GlowPass.h` | 陰影、光照快取、光束、光暈 |
| `Preview/Stream.h` | 地圖格的載入和換新，邊開邊準備前方；太快時先缺著、背景補 |
| `Preview/Visibility.h`、`DrawPlan.h`、`DrawBatch.h` | 哪些要畫、遠近換細節 |
| `Preview/Choice.h`、`Adaptive.h`、`RenderPolicy.h`、`GpuTiming.h`、`GpuParts.h` | 量耗時、自動選畫法；`GpuParts.h` 是每種表面各花多少 GPU 時間 |
| `Preview/Traffic.h`、`traffic.frag` | 其他車輛 |
| `Preview/Spray.h`、`Wetness.h`、`Storm.h`、`Weather.h`、`TyreTrails.h`、`RoadMemory.h`、`Felled.h` | 水花、積水、雷電、天氣、胎痕、撞倒的東西 |
| `Preview/SessionStore.h`、`PipelineStore.h` | 續玩存檔、著色器快取（每版要改 `build`） |

## Android 介面（`Preview/src/`）
| 檔案 | 用途 |
|---|---|
| `Main.java` | 主畫面、按鈕、選單、儀表；常數和 C++ 共用 |
| `Motor.java`、`ShiftSounds.java`、`Effects.java` | 引擎、飛機、水聲、換檔和撞擊聲 |
| `Pads.java`、`Wheel.java` | 按鍵位置、方向盤 |
| `Board.java`、`RouteDialog.java` | 各頁共用的繪圖、線上路線輸入 |
| `Garage.java`、`Tuning.java`、`Wallet.java`、`Events.java`、`Stages.java` | 車庫、改裝、金錢、賽事 |
| `Opening.java`、`Film.java`、`PhotoMode.java`、`Postcards.java`、`Diary.java`、`Trip.java`、`CoDriver.java`、`CityMemory.java` | 開場、拍照、風景、日記、副駕 |
| `Boost.java`、`BenchLog.java`、`BenchPower.java`、`PowerTest.java` | 效能提示、測試、功耗 |
| `Source/NeonDrive/Android/DriveReport*.java` | 效能紀錄：存在手機、分享 |

## 測試和打包
| 檔案 | 用途 |
|---|---|
| `Tests/*.cpp` | 45 項自動測試，城市看 `RealCityTests.cpp` |
| `docs/AUDIT.md` | 外部審查的 44 項問題、位置、哪些已對過程式（1.83 修好第一批） |
| `docs/HISTORY.md` | 1.0–1.82 各版做了什麼、為什麼 |
| `Tests/CheckHandoff.py` | 打包前檢查 HANDOFF.md 和本檔有沒有更新，沒更新就停止打包 |
| `Tests/Host/` | 在電腦上畫出畫面 |
| `Tests/Tools/dev/` | 常用輔助腳本，先跑 `setup.sh` |
| `Tests/Tools/dev/logs.py` | 把手機效能紀錄併進私人倉庫 `game-logs` 的 `performance.csv`，去重、排序 |
| `Tests/VerifySunbreak.ps1`、`.github/workflows/` | 打包、簽章、核對版本；推 `release/**` 觸發 |
| `Tests/Tools/*_sounds.py` | 製作聲音 |
| `Receiver/` | 電腦端效能接收器 |
