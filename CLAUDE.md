# 給接手的 AI：從這裡開始

1. 先讀 **HANDOFF.md**：規則、現況、接下來要做什麼。它永遠是最新的，不用回頭看舊對話。
2. 要找程式在哪裡，看 **docs/FILES.md**：每個檔案在做什麼。
3. 目前進度在分支 `work/next`；已打包的版本在 `release/0.xx`；城市地圖包在 `maps`。`main` 很舊，不要從那裡開始改。

## 每次做完一版，推 `release/**` 之前一定要做
**系統會檢查**：HANDOFF.md 的「現況」沒寫到新版本、或 docs/FILES.md 漏了檔案，GitHub 會直接停止打包。先跑 `python3 Tests/CheckHandoff.py`。內容要真的寫清楚，不要只為了通過而補版本號。
- 更新 HANDOFF.md：做完的刪掉，寫上新的現況、還沒解決的、下一步、踩過的坑。只留最近兩版，保持短。
- 新增、刪除或改變用途的檔案，更新 docs/FILES.md。
- 新的輔助腳本放進 `Tests/Tools/dev/`，不要只留在 /tmp。
- 把這些推到 `work/next`，再跟使用者說下一步。
- 這是公開倉庫：密碼、金鑰、簽章檔、配對碼都不能放。使用者的效能紀錄經他同意，合併放在分支 `logs`（`performance.csv`），不要放進別的分支。
